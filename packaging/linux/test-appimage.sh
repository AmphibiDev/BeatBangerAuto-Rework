set -euo pipefail

file=$(realpath "$1")
distro=$2
image="beatbanger-test-${distro//:/-}"
docker build --build-arg BASE="$distro" -t "$image" - <<'DOCKERFILE'
ARG BASE=ubuntu:22.04
FROM $BASE
ENV LANG=C.UTF-8
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    xvfb xauth xdotool fonts-dejavu-core libgl1-mesa-dri libegl1 libopengl0 libgl1 \
    libfontconfig1 libdbus-1-3 libglib2.0-0 libx11-xcb1 libxkbcommon0 libsm6 libxrender1 \
    libwayland-client0 libwayland-cursor0 libwayland-egl1 libssl3 libzstd1 libbrotli1 \
    && useradd -m tester
USER tester
WORKDIR /home/tester
DOCKERFILE

docker run --rm --network none -v "$file:/app.AppImage:ro" "$image" \
    timeout 45 xvfb-run -a bash -euc '
        . /etc/os-release
        echo "$PRETTY_NAME | $(uname -m) | $(getconf GNU_LIBC_VERSION)"
        /app.AppImage --appimage-extract-and-run --seconds 16 &
        pid=$!
        sleep 11
        kill -0 "$pid"
        xdotool search --onlyvisible --name "^BeatBangerAuto Rework$" getwindowname
        wait "$pid"
    '
