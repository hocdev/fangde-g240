#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd "$(dirname "$0")" && pwd)
output="${1:-/usr/lib/x86_64-linux-gnu/found-desktop/libcdos-desktop.so}"
mutter_libdir="${2:-/usr/lib/x86_64-linux-gnu}"
desktop_libdir="${3:-/usr/lib/x86_64-linux-gnu}"
mutter_headers="$script_dir/../st/mutter-6"
croco_sources="$script_dir/../../../vos-compat-libs/src/libcroco"
source_dir="$script_dir/found-desktop-4.0.5"

work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

mkdir -p "$work/pc" "$work/lib"

ln -s "$mutter_libdir/libmutter-6.so.0.0.0" "$work/lib/"
ln -s "$mutter_libdir/mutter-6/libmutter-clutter-6.so.0.0.0" "$work/lib/"
ln -s "$mutter_libdir/mutter-6/libmutter-cogl-6.so.0.0.0" "$work/lib/"
ln -s "$mutter_libdir/mutter-6/libmutter-cogl-pango-6.so.0.0.0" "$work/lib/"
ln -s "$mutter_libdir/mutter-6/libmutter-cogl-path-6.so.0.0.0" "$work/lib/"
bash "$croco_sources/build.sh" "$work/lib/libcroco-0.6.so.3"

for library in libmutter-6 mutter-clutter-6 mutter-cogl-6 mutter-cogl-pango-6; do
    soname="$library"
    if [[ "$library" == mutter-* ]]; then
        soname="lib$library"
    fi
    cat > "$work/pc/$library.pc" <<EOF
libdir=$work/lib
typelibdir=$work/lib

Name: $library
Description: Found Desktop Mutter 6 dependency
Version: 3.36.11
Requires: graphene-1.0 gio-2.0 gdk-x11-3.0 json-glib-1.0 glesv2 cairo pango gsettings-desktop-schemas
Libs: -L"\${libdir}" -Wl,--allow-shlib-undefined -l:$soname.so.0.0.0
Cflags: -I"$mutter_headers" -I"$mutter_headers/clutter" -I"$mutter_headers/cogl" -DCLUTTER_ENABLE_EXPERIMENTAL_API -DCOGL_ENABLE_EXPERIMENTAL_API
EOF
done

cat > "$work/pc/libcroco-0.6.pc" <<EOF
Name: libcroco
Description: Vendored libcroco 0.6.13
Version: 0.6.13
Requires: libxml-2.0 glib-2.0
Libs: -L"$work/lib" -l:libcroco-0.6.so.3
Cflags: -I"$croco_sources"
EOF

cat > "$work/pc/libfound-desktop-4.pc" <<EOF
Name: libfound-desktop-4
Description: Found Desktop session library
Version: 4.0.10
Libs: -L"$desktop_libdir" -Wl,--allow-shlib-undefined -l:libfound-desktop-4.so.0.0.0
EOF

export PKG_CONFIG_PATH="$work/pc${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
meson setup "$work/build" "$source_dir" \
    --prefix=/usr \
    --libdir=lib/x86_64-linux-gnu \
    --libexecdir=libexec \
    --buildtype=plain \
    -Dtests=false \
    -Dgtk_doc=false \
    -Dintrospection=false \
    -Dalsa=false

ninja -C "$work/build" -j"$(nproc)" src/libcdos-desktop.so

patchelf --set-rpath '$ORIGIN:/usr/lib/x86_64-linux-gnu/mutter-6' "$work/build/src/libcdos-desktop.so"
install -D -s -m 755 "$work/build/src/libcdos-desktop.so" "$output"
echo "Built and installed $output cleanly from source."
