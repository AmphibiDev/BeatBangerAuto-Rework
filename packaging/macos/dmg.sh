set -euo pipefail

disk_image() {
    local delay output
    for delay in 2 4 8; do
        if output=$(hdiutil "$@" 2>&1); then
            printf '%s\n' "$output"
            return 0
        fi
        printf '%s\n' "$output" >&2
        [[ $output == *"Resource busy"* ]] || return 1
        sleep "$delay"
    done
    hdiutil "$@"
}

work=$(mktemp -d)
root="$work/image"
mount="$work/mount"
app="$root/BeatBangerAuto.app"
mkdir -p "$root" "$mount"
ditto "$1" "$app"
ln -s /Applications "$root/Applications"
codesign --force --sign - --entitlements resources/BeatBangerAuto.entitlements "$app"

disk_image create -volname BeatBangerAuto -srcfolder "$root" -fs HFS+ -format UDZO -ov "$2"
hdiutil verify "$2"
disk_image attach "$2" -readonly -nobrowse -mountpoint "$mount"
trap 'disk_image detach "$mount"' EXIT
test "$(readlink "$mount/Applications")" = /Applications
app="$mount/BeatBangerAuto.app"
exe="$app/Contents/MacOS/BeatBangerAuto"
plist="$app/Contents/Info.plist"
plutil -lint "$plist"
test "$(plutil -extract CFBundleExecutable raw "$plist")" = BeatBangerAuto
test "$(plutil -extract CFBundleShortVersionString raw "$plist")" = "$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' build/CMakeCache.txt)"
test -s "$app/Contents/Resources/BeatBangerAuto.icns"
codesign --verify --strict --all-architectures "$app"
lipo "$exe" -verify_arch arm64 x86_64

for arch in arm64 x86_64; do
    otool -arch "$arch" -L "$exe" | awk '
        NR == 1 { next }
        $1 ~ /^\/usr\/lib\// || $1 ~ /^\/System\/Library\// { next }
        { print "Unexpected dependency:", $0 > "/dev/stderr"; failed = 1 }
        END { if (failed || NR < 2) exit 1 }
    '
done

cd "$work"
env -i PATH=/usr/bin:/bin HOME="$work" TMPDIR="$work" \
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
    "$exe" --offline --seconds 2
