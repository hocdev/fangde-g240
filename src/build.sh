#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT_DIR="${1:-$SCRIPT_DIR/../custom-debs}"
MUTTER_LIBDIR="${2:-/usr/lib/x86_64-linux-gnu}"
DESKTOP_LIBDIR="${3:-/usr/lib/x86_64-linux-gnu}"

mkdir -p "$OUT_DIR"

build_c_exec() {
    local src="$1"
    local out="$2"
    shift 2
    mkdir -p "$(dirname "$out")"
    local -a cflags=() libs=()
    if (($# > 0)); then
        read -r -a cflags <<< "$(pkg-config --cflags "$@")"
        read -r -a libs <<< "$(pkg-config --libs "$@")"
    fi
    gcc -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2 \
        "${cflags[@]}" "$src" "${libs[@]}" -o "$out"
    strip --strip-unneeded "$out"
    chmod 0755 "$out"
}

build_found_desktop_common() {
    local src_dir="$SCRIPT_DIR/found-desktop-common"
    local out_deb="$OUT_DIR/found-desktop-common_4.0.5-m117+1nfs5_all.deb"
    local stage
    stage=$(mktemp -d)
    trap 'rm -rf -- "$stage"' RETURN

    cp -a "$src_dir/." "$stage/"
    chmod 0755 "$stage/DEBIAN/postinst"
    (cd "$stage" && find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums)
    dpkg-deb --root-owner-group --build "$stage" "$out_deb"
    echo "Built $out_deb"
}

build_found_desktop() {
    local src_dir="$SCRIPT_DIR/found-desktop"
    local out_deb="$OUT_DIR/found-desktop_4.0.5-m117+1nfs5_amd64.deb"
    local stage
    stage=$(mktemp -d)
    trap 'rm -rf -- "$stage"' RETURN

    cp -a "$src_dir/." "$stage/"
    rm -rf -- "$stage/src"
    chmod 0755 "$stage/DEBIAN/postinst"
    chmod 0755 "$stage/usr/bin/cdos-launcher" "$stage/usr/bin/cdos-session-cdos" "$stage/usr/bin/found-systray-manager"

    echo "=== [1/4] Building helper executables ==="
    build_c_exec "$src_dir/src/apt-tools-clear.c" "$stage/usr/bin/apt-tools-clear" glib-2.0
    build_c_exec "$src_dir/src/apt-tools-remove.c" "$stage/usr/bin/apt-tools-remove" gio-unix-2.0 gtk+-3.0
    build_c_exec "$src_dir/src/found-desktop-settings.c" "$stage/usr/bin/found-desktop-settings" gio-2.0
    build_c_exec "$src_dir/src/found-screensaver.c" "$stage/usr/bin/found-screensaver" gio-2.0
    build_c_exec "$src_dir/src/found-nm-dialogs.c" "$stage/usr/bin/found-nm-dialogs" libnm libnma gtk+-3.0

    local desktop_rpath="/usr/lib/x86_64-linux-gnu/mutter-6:/usr/lib/x86_64-linux-gnu/found-desktop"
    mkdir -p "$stage/usr/libexec"
    local -a gio_cflags=() gio_libs=()
    read -r -a gio_cflags <<< "$(pkg-config --cflags gio-2.0)"
    read -r -a gio_libs <<< "$(pkg-config --libs gio-2.0)"
    gcc -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wall -Wextra -Wno-unused-parameter \
        "${gio_cflags[@]}" \
        "$src_dir/src/cdos-user-verify.c" \
        "$DESKTOP_LIBDIR/libfound-desktop-4.so.0.0.0" \
        "${gio_libs[@]}" -Wl,--allow-shlib-undefined "-Wl,-rpath,$desktop_rpath" -lpam \
        -o "$stage/usr/libexec/cdos-user-verify"
    strip --strip-unneeded "$stage/usr/libexec/cdos-user-verify"
    chmod 0755 "$stage/usr/libexec/cdos-user-verify"

    echo "=== [2/4] Building libgvc.so and libst-1.0.so ==="
    local pkg_libdir="$stage/usr/lib/x86_64-linux-gnu/found-desktop"
    bash "$src_dir/src/gvc/build.sh" "$pkg_libdir/libgvc.so"
    strip --strip-unneeded "$pkg_libdir/libgvc.so"
    bash "$src_dir/src/st/build.sh" "$pkg_libdir/libst-1.0.so" "$MUTTER_LIBDIR"
    strip --strip-unneeded "$pkg_libdir/libst-1.0.so"

    echo "=== [3/4] Building libcdos-desktop.so ==="
    bash "$src_dir/src/cdos-desktop-recovery/build.sh" "$pkg_libdir/libcdos-desktop.so" "$MUTTER_LIBDIR" "$DESKTOP_LIBDIR"

    echo "=== [4/4] Building cdos-desktop executable and packing .deb ==="
    local -a cdos_cflags=() cdos_libs=()
    read -r -a cdos_cflags <<< "$(pkg-config --cflags gio-2.0 atk-bridge-2.0 gtk+-3.0)"
    read -r -a cdos_libs <<< "$(pkg-config --libs gio-2.0 atk-bridge-2.0 gtk+-3.0)"
    gcc -O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wall -Wextra -Wno-unused-parameter \
        "${cdos_cflags[@]}" \
        "$src_dir/src/cdos-desktop.c" \
        "$pkg_libdir/libcdos-desktop.so" \
        "$MUTTER_LIBDIR/libmutter-6.so.0.0.0" \
        "$MUTTER_LIBDIR/mutter-6/libmutter-clutter-6.so.0.0.0" \
        "${cdos_libs[@]}" -Wl,--allow-shlib-undefined "-Wl,-rpath,$desktop_rpath" \
        -o "$stage/usr/bin/cdos-desktop"
    strip --strip-unneeded "$stage/usr/bin/cdos-desktop"
    chmod 0755 "$stage/usr/bin/cdos-desktop"

    (cd "$stage" && find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums)
    dpkg-deb --root-owner-group --build "$stage" "$out_deb"
    echo "Built $out_deb"
}

build_found_control_center() {
    local src_dir="$SCRIPT_DIR/found-control-center"
    local out_deb="$OUT_DIR/found-control-center_3.38.5-m120+1nfs5_amd64.deb"
    local stage
    stage=$(mktemp -d)
    trap 'rm -rf -- "$stage"' RETURN

    cp -a "$src_dir/." "$stage/"
    rm -rf -- "$stage/src"

    echo "=== Building found-control-center ==="
    bash "$src_dir/src/build.sh" "$stage/usr/bin/found-control-center" "$DESKTOP_LIBDIR"
    bash "$src_dir/src/search-provider/build.sh" "$stage/usr/libexec/gnome-control-center-search-provider"
    build_c_exec "$src_dir/src/cc-remote-login-helper.c" "$stage/usr/libexec/cc-remote-login-helper" gio-2.0
    build_c_exec "$src_dir/src/gnome-control-center-print-renderer.c" "$stage/usr/libexec/gnome-control-center-print-renderer" gtk+-3.0 epoxy

    (cd "$stage" && find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums)
    dpkg-deb --root-owner-group --build "$stage" "$out_deb"
    echo "Built $out_deb"
}

build_found_desktop_common
build_found_desktop
build_found_control_center
