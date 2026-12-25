set -euo pipefail

input=$1
output=$2
install -m 755 "$input" "$output"
lipo "$output" -verify_arch arm64 x86_64

for arch in arm64 x86_64; do
    otool -arch "$arch" -L "$output" | awk '
        NR == 1 { next }
        $1 ~ /^\/usr\/lib\// || $1 ~ /^\/System\/Library\// { next }
        { print "Unexpected dependency:", $0 > "/dev/stderr"; failed = 1 }
        END { if (failed || NR < 2) exit 1 }
    '
done

codesign --force --sign - --identifier dev.amphibi.BeatBangerAuto \
    --entitlements resources/BeatBangerAuto.entitlements "$output"
codesign --verify --strict --all-architectures "$output"

test_dir=$(mktemp -d)
install -m 755 "$output" "$test_dir/BeatBangerAuto"
cd "$test_dir"
env -i PATH=/usr/bin:/bin HOME="$test_dir" TMPDIR="$test_dir" \
    QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
    ./BeatBangerAuto --offline --seconds 2
