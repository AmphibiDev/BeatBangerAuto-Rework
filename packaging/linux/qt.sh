set -euo pipefail

prefix=${QT_ROOT_DIR:?}
version=${QT_VERSION:?}
root="$RUNNER_TEMP/qt-src"
mkdir -p "$root"
cd "$root"

build_module() {
    local module=$1 digest=$2
    local archive="$module-everywhere-src-$version.tar.xz"
    curl -fsSL --retry 3 "https://download.qt.io/archive/qt/${version%.*}/$version/submodules/$archive" -o "$archive"
    echo "$digest  $archive" | sha256sum --check
    mkdir "$module" "build-$module"
    tar -xf "$archive" -C "$module" --strip-components=1
    (
        cd "build-$module"
        if [[ $module == qtbase ]]; then
            ../qtbase/configure -prefix "$prefix" -release -shared -nomake tests -nomake examples \
                -no-icu -no-feature-gtk3 -no-feature-libproxy -no-feature-cups -openssl-runtime \
                -qt-pcre -qt-harfbuzz -qt-freetype -qt-libpng -qt-libjpeg -xcb -opengl desktop
        else
            "$prefix/bin/qt-cmake" -S "../$module" -B . -G Ninja -DCMAKE_BUILD_TYPE=Release \
                -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF
        fi
        cmake --build . --parallel 4
        cmake --install . --strip
    )
}

build_module qtbase 5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22
build_module qtshadertools 805046b8b7757665586890b375940047e874ae3ab00adb6d3f2b38fc6b200b1c
build_module qtdeclarative 215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430
