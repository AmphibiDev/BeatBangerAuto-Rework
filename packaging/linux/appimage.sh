set -euo pipefail

target=${1:?Missing AppImage output path}
arch=$(uname -m)
case "$arch:${target##*/}" in
    x86_64:BeatBangerAuto-x86_64.AppImage) machine=62 ;;
    aarch64:BeatBangerAuto-aarch64.AppImage) machine=183 ;;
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
for plugin in qxcb qwayland qoffscreen; do
    check_arch "AppDir/usr/plugins/platforms/lib$plugin.so"
done

ldd AppDir/usr/bin/BeatBangerAuto AppDir/usr/plugins/platforms/libqxcb.so \
    | awk '$2 == "=>" && $3 ~ /^\// { print $1, $3 }' | sort -u > runtime-libs.txt
while read -r name path; do
    case "$name" in
        libxcb-dri2.so.*|libxcb-dri3.so.*) continue ;;
        libxcb-*.so.*|libxkbcommon-x11.so.*|libgssapi_krb5.so.*|libkrb5*.so.*|libk5crypto.so.*|libkeyutils.so.*)
            install -m755 "$path" "AppDir/usr/lib/$name"
            patchelf --set-rpath '$ORIGIN' "AppDir/usr/lib/$name"
            ;;
    esac
done < runtime-libs.txt

find AppDir/usr -type f \( -name '*.so*' -o -name BeatBangerAuto \) -exec readelf -W --version-info {} + > versions.txt
required=$(grep -oE 'GLIBC_[0-9]+(\.[0-9]+)+' versions.txt | sort -Vu | tail -1)
echo "Highest required glibc symbol version: $required"
dpkg --compare-versions "${required#GLIBC_}" le 2.35

install -Dm644 packaging/linux/BeatBangerAuto.desktop AppDir/usr/share/applications/BeatBangerAuto.desktop
install -Dm644 -t AppDir/usr/share/metainfo packaging/linux/*.metainfo.xml
ln -s usr/share/applications/BeatBangerAuto.desktop AppDir/BeatBangerAuto.desktop
desktop-file-validate AppDir/BeatBangerAuto.desktop
install -m644 resources/images/btn_on.png AppDir/BeatBangerAuto.png
ln -s BeatBangerAuto.png AppDir/.DirIcon
ln -s usr/bin/BeatBangerAuto AppDir/AppRun
appstreamcli validate-tree AppDir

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
