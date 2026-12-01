#!/bin/sh
# Register my_loader with DKMS and build it for every installed kernel
# that has headers.  Usage:  sudo ./install.sh [--autoload]
set -eu

NAME=rpi-i2s-audio
VER=$(sed -n 's/^PACKAGE_VERSION="\(.*\)"/\1/p' "$(dirname "$0")/dkms.conf")
SRC=/usr/src/$NAME-$VER

[ "$(id -u)" -eq 0 ] || { echo "run as root (sudo)" >&2; exit 1; }
command -v dkms >/dev/null || { echo "dkms not found: sudo apt install dkms" >&2; exit 1; }

# Re-install cleanly if this version is already registered
if dkms status -m "$NAME" -v "$VER" 2>/dev/null | grep -q .; then
    dkms remove "$NAME/$VER" --all
fi

rm -rf "$SRC"
mkdir -p "$SRC"
cp "$(dirname "$0")"/dkms.conf "$(dirname "$0")"/Kbuild \
   "$(dirname "$0")"/Makefile "$(dirname "$0")"/my_loader.c "$SRC"/

dkms add "$NAME/$VER"

built=0
for kdir in /lib/modules/*; do
    k=$(basename "$kdir")
    if [ -e "$kdir/build/Makefile" ]; then
        dkms install "$NAME/$VER" -k "$k" && built=1
    else
        echo "skip $k (no headers in $kdir/build)"
    fi
done
[ "$built" -eq 1 ] || echo "WARNING: nothing built. Install kernel headers first." >&2

# Old hand-built copies would shadow / conflict with the DKMS one
old=$(find /lib/modules -name 'my_loader.ko*' -not -path '*/updates/dkms/*' 2>/dev/null || true)
if [ -n "$old" ]; then
    echo
    echo "NOTE: hand-built my_loader found outside DKMS. Remove it, then run depmod:"
    echo "$old" | sed 's/^/  /'
fi

if [ "${1:-}" = "--autoload" ]; then
    echo my_loader > /etc/modules-load.d/$NAME.conf
    echo "autoload: /etc/modules-load.d/$NAME.conf"
fi

dkms status -m "$NAME"
