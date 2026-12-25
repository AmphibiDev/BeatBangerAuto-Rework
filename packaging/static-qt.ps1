param(
    [Parameter(Mandatory)][string]$Version,
    [Parameter(Mandatory)][string]$Prefix
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$modules = [ordered]@{
    qtbase = '5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22'
    qtshadertools = '805046b8b7757665586890b375940047e874ae3ab00adb6d3f2b38fc6b200b1c'
    qtdeclarative = '215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430'
}

$series = ([version]$Version).ToString(2)
$root = Join-Path ([IO.Path]::GetTempPath()) "beatbanger-qt-$Version"
$cmakeOptions = @('-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DQT_BUILD_TESTS=OFF', '-DQT_BUILD_EXAMPLES=OFF')
$configureOptions = @('-prefix', $Prefix, '-release', '-static', '-nomake', 'tests', '-nomake', 'examples', '-no-openssl')

if ($IsMacOS) {
    $curl = '/usr/bin/curl'
    $tar = '/usr/bin/tar'
    $configure = 'configure'
    $qtCmake = Join-Path $Prefix 'bin/qt-cmake'
    $macOptions = @('-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64', '-DCMAKE_OSX_DEPLOYMENT_TARGET=14.0')
    $cmakeOptions += $macOptions
    $configureOptions += '-no-framework', '-securetransport', '-no-pkg-config', '-no-dbus', '-no-glib', '-no-icu', '-no-zstd'
    $configureOptions += '-no-fontconfig', '-no-feature-brotli', '-qt-pcre', '-qt-harfbuzz', '-qt-freetype', '-qt-libpng', '-qt-libjpeg'
    $configureOptions += '--'
    $configureOptions += $macOptions
} elseif ($IsWindows) {
    $curl = 'curl.exe'
    $tar = 'tar.exe'
    $configure = 'configure.bat'
    $qtCmake = Join-Path $Prefix 'bin/qt-cmake.bat'
    $cmakeOptions += '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded'
    $configureOptions += '-static-runtime', '-schannel'
} else {
    throw 'This build script requires macOS or Windows.'
}

foreach ($name in $modules.Keys) {
    $source = Join-Path $root $name
    $build = Join-Path $root "build-$name"
    $archive = "$name-everywhere-src-$Version.tar.xz"
    New-Item -ItemType Directory -Path $source, $build -Force | Out-Null
    Push-Location $build
    try {
        & $curl --fail --location --retry 3 "https://download.qt.io/archive/qt/$series/$Version/submodules/$archive" -o $archive
        if ((Get-FileHash -Algorithm SHA256 $archive).Hash -ne $modules[$name]) {
            throw "Invalid Qt source archive: $archive"
        }
        & $tar -xf $archive -C $source --strip-components=1

        if ($name -eq 'qtbase') {
            & (Join-Path $source $configure) @configureOptions
        } else {
            & $qtCmake -S $source -B . @cmakeOptions
        }

        cmake --build . --parallel 3
        cmake --install .
    } finally {
        Pop-Location
    }
}
