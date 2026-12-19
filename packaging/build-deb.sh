#!/bin/sh
set -eu
src=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
[ "$(dpkg --print-architecture)" = amd64 ] || { echo 'Build on amd64' >&2; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cmake -S "$src" -B "$tmp/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$tmp/build" --parallel 2
root="$tmp/pkg"
install -Dm755 "$tmp/build/rog-ally-rgb-gui" "$root/usr/bin/rog-ally-rgb-gui"
install -Dm755 "$src/backend/rog-ally-rgb" "$root/usr/bin/rog-ally-rgb"
install -Dm644 "$src/backend/rog_ally_rgb.py" "$root/usr/lib/rog-ally-rgb/rog_ally_rgb.py"
install -Dm644 "$src/packaging/io.github.Weiming0811.ROGAllyRGB.desktop" "$root/usr/share/applications/io.github.Weiming0811.ROGAllyRGB.desktop"
for size in 48 256; do
    install -Dm644 "$src/packaging/icons/rog-ally-rgb-$size.png" "$root/usr/share/icons/hicolor/${size}x${size}/apps/rog-ally-rgb.png"
done
install -Dm644 "$src/packaging/rog-ally-rgb-dpms-sync.desktop" "$root/etc/xdg/autostart/rog-ally-rgb-dpms-sync.desktop"
install -Dm644 "$src/packaging/99-rog-ally-rgb.rules" "$root/lib/udev/rules.d/99-rog-ally-rgb.rules"
install -Dm644 "$src/README.md" "$root/usr/share/doc/rog-ally-rgb/README.md"
mkdir -p "$root/DEBIAN"
cat > "$root/DEBIAN/control" <<'EOF'
Package: rog-ally-rgb
Version: 1.1.1
Section: utils
Priority: optional
Architecture: amd64
Maintainer: Weiming0811
Depends: libc6 (>= 2.34), libstdc++6, libgcc-s1, libqt5widgets5 (>= 5.12), libqt5gui5, libqt5core5a, x11-xserver-utils, python3 (>= 3.10), python3-venv, udev
Recommends: python3-dev, gcc
Description: Desktop joystick-ring RGB control for the original ROG Ally
 Controls lighting effects, brightness and color, with optional X11 DPMS sync.
 The per-user Handheld Daemon library is installed separately with --setup.
EOF
mkdir -p "$src/dist"
dpkg-deb --root-owner-group --build "$root" "$src/dist/rog-ally-rgb_1.1.1_amd64.deb"
(cd "$src/dist"; sha256sum rog-ally-rgb_1.1.1_amd64.deb > SHA256SUMS)
