cmake_minimum_required(VERSION 3.18)
if(CMAKE_HOST_APPLE)
    cmake_minimum_required(VERSION 3.21.1)
endif()

set(BEATBANGER_RELEASE_VERSION "0.7.1" CACHE STRING "Application version")
if(NOT BEATBANGER_RELEASE_VERSION MATCHES "^[0-9]+[.][0-9]+([.][0-9]+)?$")
    message(FATAL_ERROR "Expected a numeric version such as 0.7.1")
endif()

project(BeatBangerAuto VERSION ${BEATBANGER_RELEASE_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Widgets Network)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
FetchContent_Declare(zstd
    URL https://codeload.github.com/facebook/zstd/tar.gz/refs/tags/v1.5.7
    URL_HASH SHA256=37d7284556b20954e56e1ca85b80226768902e2edabd3b649e9e72c0c9012ee3
    SOURCE_SUBDIR lib
)
FetchContent_MakeAvailable(zstd)
file(GLOB ZSTD_SOURCES "${zstd_SOURCE_DIR}/lib/common/*.c" "${zstd_SOURCE_DIR}/lib/decompress/*.c")
add_library(BeatBangerZstd STATIC ${ZSTD_SOURCES})
target_include_directories(BeatBangerZstd PUBLIC "${zstd_SOURCE_DIR}/lib")
target_compile_definitions(BeatBangerZstd PRIVATE ZSTD_DISABLE_ASM)

qt_standard_project_setup(REQUIRES 6.8)

if(WIN32)
    set(PROCESS_SOURCE src/platform/windows/processmanager.cpp)
    set(APP_PLATFORM_SOURCES resources/appicon.rc)
elseif(APPLE)
    option(BEATBANGER_MACOS_STANDALONE "Link a single macOS executable with static Qt" ON)
    set(PROCESS_SOURCE src/platform/macos/processmanager.cpp)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(PROCESS_SOURCE src/platform/linux/processmanager.cpp)
else()
    message(FATAL_ERROR "BeatBangerAuto supports Windows, Linux and macOS")
endif()

qt_add_executable(BeatBangerAuto
    src/main.cpp
    ${APP_PLATFORM_SOURCES}
)

if(MINGW)
    target_link_options(BeatBangerAuto PRIVATE -s -static -static-libgcc -static-libstdc++)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_target_properties(BeatBangerAuto PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")
endif()

target_compile_definitions(BeatBangerAuto PRIVATE BEATBANGER_VERSION="${PROJECT_VERSION}")

qt_add_qml_module(BeatBangerAuto
    URI BeatBangerAuto
    VERSION 1.0
    QML_FILES
        qml/Main.qml
    SOURCES
        src/core/memoryscanner.h
        src/core/memoryscanner.cpp
        src/core/autoplaysession.h
        src/core/autoplaysession.cpp
        src/platform/processmanager.h
        ${PROCESS_SOURCE}
        src/utils/gamedetector.h
        src/utils/gamedetector.cpp
        src/utils/releaseversion.h
        src/utils/updatemanager.h
        src/utils/updatemanager.cpp
    RESOURCES
        resources/resources.qrc
)

set_target_properties(BeatBangerAuto PROPERTIES WIN32_EXECUTABLE TRUE)

if(APPLE AND BEATBANGER_MACOS_STANDALONE)
    get_target_property(QT_CORE_TYPE Qt6::Core TYPE)
    if(NOT QT_CORE_TYPE STREQUAL "STATIC_LIBRARY")
        message(FATAL_ERROR "Standalone macOS builds require static Qt. Use packaging/static-qt.ps1 or set BEATBANGER_MACOS_STANDALONE=OFF for a development bundle.")
    endif()

    set(MAC_EXECUTABLE "BeatBangerAuto-macOS-Universal")
    set(MAC_PLIST "${CMAKE_CURRENT_BINARY_DIR}/BeatBangerAuto.plist")
    configure_file(packaging/macos/Info.plist.in "${MAC_PLIST}" @ONLY)
    set_target_properties(BeatBangerAuto PROPERTIES
        MACOSX_BUNDLE FALSE
        OUTPUT_NAME "${MAC_EXECUTABLE}"
        LINK_DEPENDS "${MAC_PLIST}"
    )
    target_link_options(BeatBangerAuto PRIVATE "LINKER:-sectcreate,__TEXT,__info_plist,${MAC_PLIST}")
elseif(APPLE)
    set_target_properties(BeatBangerAuto PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "dev.amphibi.BeatBangerAuto"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME YES
        XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/BeatBangerAuto.entitlements"
    )
endif()

target_link_libraries(BeatBangerAuto
    PRIVATE BeatBangerZstd
    PRIVATE Qt6::Quick
    PRIVATE Qt6::Widgets
    PRIVATE Qt6::Network
)

if(APPLE AND BEATBANGER_MACOS_STANDALONE)
    qt_import_plugins(BeatBangerAuto
        INCLUDE Qt6::QCocoaIntegrationPlugin Qt6::QOffscreenIntegrationPlugin Qt6::QSecureTransportBackendPlugin
    )
endif()

include(GNUInstallDirs)
install(TARGETS BeatBangerAuto
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if((APPLE AND NOT BEATBANGER_MACOS_STANDALONE) OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND Qt6_VERSION VERSION_GREATER_EQUAL 6.10)
        set(deploy_plugins INCLUDE_PLUGINS qxcb qwayland qoffscreen)
    endif()

    qt_generate_deploy_qml_app_script(
        TARGET BeatBangerAuto
        OUTPUT_SCRIPT deploy_script
        ${deploy_plugins}
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${deploy_script})
endif()

option(BUILD_TESTING "Build BeatBangerAuto tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    if(MINGW)
        add_link_options(-static -static-libgcc -static-libstdc++)
    endif()
    add_executable(ReleaseTests tests/release.cpp)
    target_link_libraries(ReleaseTests PRIVATE Qt6::Core)
    add_test(NAME ReleaseTests COMMAND ReleaseTests)

    add_executable(DesktopTests tests/desktop.cpp src/utils/gamedetector.cpp)
    target_link_libraries(DesktopTests PRIVATE Qt6::Core BeatBangerZstd)
    add_test(NAME DesktopTests COMMAND DesktopTests)

    add_executable(TestGame tests/game.cpp)
    set_target_properties(TestGame PROPERTIES OUTPUT_NAME BeatBanger RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fixture")

    add_executable(SessionTests tests/session.cpp src/core/autoplaysession.cpp src/utils/gamedetector.cpp ${PROCESS_SOURCE})
    target_link_libraries(SessionTests PRIVATE Qt6::Core BeatBangerZstd)
    add_dependencies(SessionTests TestGame)
    add_test(NAME SessionTests COMMAND SessionTests $<TARGET_FILE:TestGame>)
    set_tests_properties(SessionTests PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
endif()
