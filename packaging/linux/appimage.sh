set -euo pipefail

target=${1:?Missing AppImage output path}
arch=$(uname -m)
case "$arch:${target##*/}" in
    x86_64:BeatBangerAuto-Linux-x86_64.AppImage) machine=62 ;;
    aarch64:BeatBangerAuto-Linux-arm64.AppImage) machine=183 ;;
    *) echo "Unexpected AppImage target $target for $arch" >&2; exit 1 ;;
esac

check_arch() {
    if [[ $(od -An -tu2 -j18 -N2 "$1") -ne $machine ]]; then
        echo "Unexpected CPU architecture in $1" >&2
        exit 1
    fi
}

cmake --install build --prefix "$PWD/AppDir/usr" --strip
check_arch AppDir/usr/bin/BeatBangerAuto
install -m644 packaging/linux/BeatBangerAuto.desktop AppDir/
install -m644 resources/images/btn_on.png AppDir/BeatBangerAuto.png
ln -s BeatBangerAuto.png AppDir/.DirIcon
ln -s usr/bin/BeatBangerAuto AppDir/AppRun

gh api repos/AppImage/type2-runtime/releases/tags/continuous \
    --jq '.assets[] | select(.name == "runtime-'"$arch"'") | [.browser_download_url, .digest] | @tsv' > runtime.tsv
read -r url digest < runtime.tsv
curl --fail --location --retry 3 "$url" -o runtime
echo "${digest#sha256:}  runtime" | sha256sum --check
check_arch runtime
mksquashfs AppDir app.squashfs -noappend -all-root -comp zstd -no-progress
cat runtime app.squashfs > "$target"
chmod +x "$target"

env -u LD_LIBRARY_PATH -u QML_IMPORT_PATH -u QML2_IMPORT_PATH -u QT_PLUGIN_PATH \
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
    "$target" --appimage-extract-and-run --offline --seconds 2
