#!/usr/bin/env bash
set -euo pipefail

sources=$(cd "$(dirname "$0")" && pwd)
target=$1
found_gtk_libdir="${2:-/usr/lib/x86_64-linux-gnu}"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

mkdir -p "$work/pc"

cat >"$work/pc/libfound-gtk3.pc" <<PC
Name: libfound-gtk3
Description: Found GTK extensions
Version: 4.0
Requires: gtk+-3.0
Cflags: -I$sources/include
Libs: -L$found_gtk_libdir -Wl,--allow-shlib-undefined -l:libfound-gtk3.so.0
PC

cat >"$work/pc/found-settings-daemon.pc" <<PC
Name: found-settings-daemon
Description: Found Settings Daemon headers
Version: 4.0.5
Cflags: -I$sources/include
PC

bash "$sources/build-print-libraries.sh" "$work/printing"
export PKG_CONFIG_PATH="$work/pc:$work/printing/prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
meson setup "$work/build" "$sources/foundui" --prefix=/usr --libexecdir=libexec \
    --wrap-mode=nodownload --buildtype=release -Dcheese=false -Dprivileged_group=sudo
ninja -C "$work/build" -j"$(nproc)" shell/found-control-center
install -D -s -m 0755 "$work/build/shell/found-control-center" "$target"
