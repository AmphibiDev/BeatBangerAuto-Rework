set -euo pipefail

icons="${2%.icns}.iconset"
mkdir -p "$icons"
for size in 16 32 128 256 512; do
    sips -z "$size" "$size" "$1" --out "$icons/icon_${size}x${size}.png" >/dev/null
    sips -z "$((size * 2))" "$((size * 2))" "$1" --out "$icons/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns -o "$2" "$icons"
