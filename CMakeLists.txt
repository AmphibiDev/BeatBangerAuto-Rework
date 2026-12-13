cmake_minimum_required(VERSION 3.18)

project(BeatBangerAuto VERSION 0.7 LANGUAGES C CXX)

set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s -static -static-libgcc -static-libstdc++")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Widgets)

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

qt_add_executable(BeatBangerAuto
    src/main.cpp
    resources/appicon.rc
)

qt_add_qml_module(BeatBangerAuto
    URI BeatBangerAuto
    VERSION 1.0
    QML_FILES
        qml/Main.qml
    SOURCES
        src/core/appcontroller.h
        src/core/appcontroller.cpp
        src/core/memoryscanner.h
        src/core/memoryscanner.cpp
        src/core/patternmatcher.h
        src/core/patternmatcher.cpp
        src/platform/windows/processmanager.h
        src/platform/windows/processmanager.cpp
        src/utils/constants.h
        src/utils/configmanager.h
        src/utils/configmanager.cpp
        src/utils/updatemanager.h
        src/utils/updatemanager.cpp
    RESOURCES
        resources/resources.qrc
)

set_target_properties(BeatBangerAuto PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(BeatBangerAuto
    PRIVATE BeatBangerZstd
    PRIVATE Qt6::Quick
    PRIVATE Qt6::Widgets
)

include(GNUInstallDirs)
install(TARGETS BeatBangerAuto
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
