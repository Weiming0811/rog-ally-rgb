#!/bin/sh
set -eu
src=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
[ "$(dpkg --print-architecture)" = amd64 ] || { echo 'Build on amd64' >&2; exit 1; }
case "${1:-jammy}" in
    jammy) version=1.1.1; depends='libc6 (>= 2.34), python3 (>= 3.10), python3-venv'; recommends='python3-dev, gcc' ;;
    focal) version=1.1.1+focal1; depends='libc6 (>= 2.31), python3 (>= 3.8)'; recommends='hicolor-icon-theme' ;;
    *) echo 'Usage: build-deb.sh [jammy|focal]' >&2; exit 2 ;;
esac
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cmake -S "$src" -B "$tmp/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$tmp/build" --parallel 2
root="$tmp/pkg"
install -Dm755 "$tmp/build/rog-ally-rgb-gui" "$root/usr/bin/rog-ally-rgb-gui"
if [ "$version" = 1.1.1+focal1 ]; then
    install -Dm755 "$src/backend/rog-ally-rgb-focal" "$root/usr/bin/rog-ally-rgb"
    install -Dm644 "$src/packaging/99-rog-ally-rgb-focal.rules" "$root/lib/udev/rules.d/99-rog-ally-rgb-focal.rules"
else
    install -Dm755 "$src/backend/rog-ally-rgb" "$root/usr/bin/rog-ally-rgb"
    install -Dm644 "$src/backend/rog_ally_rgb.py" "$root/usr/lib/rog-ally-rgb/rog_ally_rgb.py"
    install -Dm644 "$src/packaging/99-rog-ally-rgb.rules" "$root/lib/udev/rules.d/99-rog-ally-rgb.rules"
fi
install -Dm644 "$src/packaging/io.github.Weiming0811.ROGAllyRGB.desktop" "$root/usr/share/applications/io.github.Weiming0811.ROGAllyRGB.desktop"
for size in 48 256; do
    install -Dm644 "$src/packaging/icons/rog-ally-rgb-$size.png" "$root/usr/share/icons/hicolor/${size}x${size}/apps/rog-ally-rgb.png"
done
install -Dm644 "$src/packaging/rog-ally-rgb-dpms-sync.desktop" "$root/etc/xdg/autostart/rog-ally-rgb-dpms-sync.desktop"
install -Dm644 "$src/README.md" "$root/usr/share/doc/rog-ally-rgb/README.md"
mkdir -p "$root/DEBIAN"
cat > "$root/DEBIAN/control" <<EOF
Package: rog-ally-rgb
Version: $version
Section: utils
Priority: optional
Architecture: amd64
Maintainer: Weiming0811
Depends: $depends, libstdc++6, libgcc-s1, libqt5widgets5 (>= 5.12), libqt5gui5, libqt5core5a, x11-xserver-utils, udev
Recommends: $recommends
Description: Desktop joystick-ring RGB control for the original ROG Ally
 Controls lighting effects, brightness and color, with optional X11 DPMS sync.
 See README.md for the backend setup for your Ubuntu version.
EOF
if [ "$version" = 1.1.1+focal1 ]; then
    cat > "$root/DEBIAN/postinst" <<'SCRIPT'
#!/bin/sh
set -e
if [ "$1" = configure ] && [ -S /run/udev/control ]; then
    udevadm control --reload-rules
    for dev in /sys/class/hidraw/hidraw*; do
        case "$(readlink -f "$dev")" in
            */1-3:1.2/0003:0B05:1ABE.*/hidraw/hidraw*) udevadm trigger --action=change "$dev" ;;
        esac
    done
    udevadm settle --timeout=5
fi
SCRIPT
    chmod 0755 "$root/DEBIAN/postinst"
fi
mkdir -p "$src/dist"
dpkg-deb --root-owner-group --build "$root" "$src/dist/rog-ally-rgb_${version}_amd64.deb"
(cd "$src/dist"; sha256sum rog-ally-rgb_"${version}"_amd64.deb > "SHA256SUMS.${version}")
