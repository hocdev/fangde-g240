#!/usr/bin/env bash
set -euo pipefail

source_dir=$(cd "$(dirname "$0")" && pwd)
packages=$(realpath "$source_dir/../../../..")
bin_dir=$1
lib_dir=$2
shift 2
if (( $# == 0 )); then
    set -- nemo-open-with nemo-connect-server
fi
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/pkgconfig" "$work/include/found"
cp "$packages/libfound-gtk3/src/found-gtk3.h" "$work/include/found/gtk.h"

cat >"$work/pkgconfig/libfound-gtk3.pc" <<EOF
Name: libfound-gtk3
Description: Found GTK3 extensions
Version: 4.0.0
Requires: gtk+-3.0
Libs: -L$lib_dir -Wl,-rpath-link,$lib_dir -l:libfound-gtk3.so.0
Cflags: -I$work/include
EOF

export PKG_CONFIG_PATH="$work/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"

meson setup "$work/build" "$source_dir/nemo-4.8.6" --prefix=/usr --libdir=lib/x86_64-linux-gnu \
    --buildtype=release -Dgtk_doc=false -Dtracker=false
targets=()
for program in "$@"; do
    targets+=("src/$program")
done
ninja -C "$work/build" -j"${VOS_JOBS:-$(nproc)}" "${targets[@]}"
tags=$(printf ',vos-%s' "$@")
meson install -C "$work/build" --no-rebuild --tags "${tags:1}" --destdir "$work/stage"
for program in "$@"; do
    install -D -s -m 755 "$work/stage/usr/bin/$program" "$bin_dir/$program"
done
