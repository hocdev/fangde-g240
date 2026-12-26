#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_ROOT="$SCRIPT_DIR"
OUT_DIR="${1:-$SCRIPT_DIR/../custom-debs}"

source "$SCRIPT_DIR/lib-build.sh"

# Build order is explicit. Directory names and Debian package names may differ.
readonly -a BASE_PACKAGES=(libmutter-6-0 libfound-desktop-4 libfound-gtk3)
readonly -a PACKAGES=(
  found-desktop-common found-desktop found-control-center found-session
  found-tools found-settings-daemon mutter-common mutter gir1.2-mutter-6
  libnemo-extension1 nemo-data gir1.2-nemo-3.0 nemo nemo-share
  vos-installer vos-appstore found-themes found-backgrounds found-icon-theme
)
declare -A PKG_DIR=() PKG_DEB=()
for control in "$SRC_ROOT"/*/DEBIAN/control "$SRC_ROOT"/*/*/DEBIAN/control; do
  [[ -f $control ]] || continue
  read -r pkg version arch < <(awk '
    { sub(/\r$/, "") }
    /^Package:/ { p=$2 }
    /^Version:/ { v=$2 }
    /^Architecture:/ { a=$2 }
    END { print p, v, a }
  ' "$control")
  if [[ -z $pkg || -z $version || -z $arch || -n ${PKG_DIR[$pkg]:-} ]]; then
    echo "Invalid or duplicate package metadata in $control" >&2
    exit 1
  fi
  PKG_DIR[$pkg]=${control%/DEBIAN/control}
  PKG_DEB[$pkg]="${pkg}_${version#*:}_${arch}.deb"
done
declare -A scheduled=()
for pkg in "${BASE_PACKAGES[@]}" "${PACKAGES[@]}"; do
  if [[ -z ${PKG_DIR[$pkg]:-} || -n ${scheduled[$pkg]:-} ]]; then
    echo "Missing or repeated package in build order: $pkg" >&2
    exit 1
  fi
  scheduled[$pkg]=1
  if [[ ${1:-} == --list ]]; then
    printf '%s\t%s\n' "${PKG_DIR[$pkg]#"$SRC_ROOT"/}" "${PKG_DEB[$pkg]}"
  fi
done
for pkg in "${!PKG_DIR[@]}"; do
  [[ -n ${scheduled[$pkg]:-} ]] || { echo "Package missing from build order: $pkg" >&2; exit 1; }
done
[[ ${1:-} != --list ]] || exit 0
source "$SCRIPT_DIR/branding.env"
mkdir -p "$OUT_DIR"

declare -rA PKG_MAKE_OUTPUT=(
  [libfound-gtk3]="usr/lib/x86_64-linux-gnu/libfound-gtk3.so.0.0.0"
  [nemo-share]="usr/lib/x86_64-linux-gnu/nemo/extensions-3.0/libnemo-share.so"
  [vos-installer]="usr/bin/vos-installer"
)

build_pkg_archive() (
  local name="$1"
  local out_deb="$OUT_DIR/${PKG_DEB[$name]}"
  local src_dir="${PKG_DIR[$name]}"
  local stage
  stage=$(mktemp -d)
  trap 'rm -rf -- "$stage"' EXIT

  echo "=== Building $name -> ${out_deb##*/} ==="
  cp -a "$src_dir/." "$stage/"

  local built_path="${PKG_MAKE_OUTPUT[$name]:-}"
  if [[ -n "$built_path" ]]; then
    make -C "$stage/src" clean
    make -C "$stage/src" -j"$VOS_JOBS" all
    install -D -s -m 0755 "$stage/src/${built_path##*/}" "$stage/$built_path"
  fi

  rm -rf -- "$stage/src" "$stage/taskbar"

  case "$name" in
    found-backgrounds)
      build_cpp "$stage/usr/libexec/found-backgrounds" "$src_dir/src/found-backgrounds.cpp" gio-2.0
      ;;
    libmutter-6-0)
      bash "$src_dir/src/mutter/build.sh" "$stage/usr/lib/x86_64-linux-gnu/mutter-6"
      ;;
    mutter)
      build_c_executable "$src_dir/src/mutter-restart-helper.c" \
        "$stage/usr/libexec/mutter-restart-helper" x11 xcomposite
      bash "$src_dir/src/wm/build.sh" "$stage" "$mutter_libdir"
      ;;
    libfound-desktop-4)
      bash "$src_dir/src/build.sh" "$stage/usr/lib/x86_64-linux-gnu/libfound-desktop-4.so.0.0.0"
      ;;
    found-session)
      local properties="$src_dir/src/properties"
      local acceleration="$src_dir/src/acceleration"
      local session_libexec="$stage/usr/lib/cdos-session"

      compile_c "$stage/usr/bin/cdos-session-properties" \
        -Wno-deprecated-declarations -I"$src_dir/src" -I"$properties" \
        -DHAVE_CONFIG_H -DVERSION=PACKAGE_VERSION \
        -DGTKBUILDER_DIR='"/usr/share/cdos-session"' \
        -- "$properties"/*.c --pkg gtk+-3.0
      build_c_executable "$src_dir/src/cdos-session-inhibit.c" \
        "$stage/usr/bin/cdos-session-inhibit" gio-2.0
      build_c_executable "$src_dir/src/cdos-session-quit.c" \
        "$stage/usr/bin/cdos-session-quit" gio-2.0
      bash "$src_dir/src/session-binary/build.sh" \
        "$session_libexec/cdos-session-binary" "${PKG_DIR[libfound-gtk3]}/src"
      compile_c "$session_libexec/cdos-session-failed" \
        -Wno-deprecated-declarations -I"$src_dir/src" \
        -- "$src_dir/src/fail-dialog/gsm-fail-whale-dialog.c" \
        --pkg gtk+-3.0 gdk-x11-3.0

      local -A accel_deps=(
        [check-accelerated]="gtk+-3.0 x11 epoxy"
        [check-accelerated-gl-helper]="glib-2.0 x11 xcomposite gl"
        [check-accelerated-gles-helper]="gtk+-3.0 x11 egl glesv2"
      )
      local helper
      for helper in check-accelerated check-accelerated-gl-helper check-accelerated-gles-helper; do
        local -a deps=()
        read -r -a deps <<< "${accel_deps[$helper]}"
        compile_c "$session_libexec/cdos-session-$helper" \
          -I"$src_dir/src" -DLIBEXECDIR='"/usr/lib/cdos-session"' \
          -DPKGDATADIR='"/usr/share/cdos-session"' \
          -- "$acceleration/cdos-session-$helper.c" --pkg "${deps[@]}"
      done
      ;;
    found-settings-daemon)
      build_c_executable "$src_dir/src/mem-usage.c" "$stage/usr/bin/mem-usage"
      make -B -C "$src_dir/src" -j"$VOS_JOBS" DESTDIR="$stage" \
        FOUND_DESKTOP_LIBRARY="$found_desktop_libdir/libfound-desktop-4.so.0.0.0"
      ;;
    libnemo-extension1)
      bash "$src_dir/src/build.sh" "$nemo_extension"
      install -D -m 0644 "$nemo_extension" "$stage/usr/lib/x86_64-linux-gnu/${nemo_extension##*/}"
      ;;
    nemo)
      build_cpp "$stage/usr/share/nemo/actions/myaction" "$src_dir/src/myaction.cpp"
      local nemo_libdir="$stage/usr/lib/x86_64-linux-gnu"
      bash "$src_dir/src/dialogs/build.sh" "$stage/usr/bin" "$found_gtk_libdir" \
        nemo nemo-desktop nemo-open-with nemo-connect-server
      bash "$src_dir/src/autorun/build.sh" "$stage/usr/bin/nemo-autorun-software"
      bash "$src_dir/src/extensions-list/build.sh" \
        "$nemo_libdir/nemo/nemo-extensions-list" "${PKG_DIR[libnemo-extension1]}/src" "$nemo_extension"
      build_c_executable "$src_dir/src/mount-smb.c" "$stage/usr/bin/mount-smb" gio-2.0
      build_c_executable "$src_dir/src/nemo-convert-metadata.c" \
        "$nemo_libdir/nemo/nemo-convert-metadata" gio-2.0 libxml-2.0
      ;;
    found-tools)
      local tool
      local -a deps
      for tool in accounts-manager json-makepot launcher-editor locale menu-editor \
                  monitors-switcher screensaver-manager user-face; do
        deps=(gtk+-3.0)
        case "$tool" in
          accounts-manager|user-face) deps+=(accountsservice) ;;
          json-makepot) deps+=(json-glib-1.0) ;;
          launcher-editor) deps+=(gio-unix-2.0) ;;
          menu-editor) deps+=(libgnome-menu-3.0 libxml-2.0) ;;
          screensaver-manager|monitors-switcher) deps+=(libxml-2.0) ;;
        esac
        build_cpp "$stage/usr/bin/found-$tool" "$src_dir/src/found-$tool.cpp" "${deps[@]}"
      done
      ;;
    found-desktop)
      bash "$src_dir/src/update-popup-theme.sh" "$stage/usr/share/found-desktop/cdos-desktop-theme.gresource"
      build_cpp "$stage/usr/bin/cdos-launcher" "$src_dir/src/cdos-launcher.cpp" gtk+-3.0
      build_cpp "$stage/usr/bin/found-systray-manager" "$src_dir/src/found-systray-manager.cpp" gtk+-3.0 json-glib-1.0
      build_c_executable "$src_dir/src/apt-tools-clear.c" "$stage/usr/bin/apt-tools-clear" glib-2.0
      build_c_executable "$src_dir/src/apt-tools-remove.c" "$stage/usr/bin/apt-tools-remove" gio-unix-2.0 gtk+-3.0
      build_c_executable "$src_dir/src/found-desktop-settings.c" "$stage/usr/bin/found-desktop-settings" gio-2.0
      build_c_executable "$src_dir/src/found-screensaver.c" "$stage/usr/bin/found-screensaver" gio-2.0
      build_c_executable "$src_dir/src/found-nm-dialogs.c" "$stage/usr/bin/found-nm-dialogs" libnm libnma gtk+-3.0

      local desktop_rpath="/usr/lib/x86_64-linux-gnu/mutter-6:/usr/lib/x86_64-linux-gnu/found-desktop"
      compile_c "$stage/usr/libexec/cdos-user-verify" \
        -Wall -Wextra -Wno-unused-parameter \
        -- "$src_dir/src/cdos-user-verify.c" "$found_desktop_libdir/libfound-desktop-4.so.0.0.0" \
        --pkg gio-2.0 \
        --ldflag -Wl,--allow-shlib-undefined "-Wl,-rpath,$desktop_rpath" -lpam

      local desktop_libdir="$stage/usr/lib/x86_64-linux-gnu/found-desktop"
      bash "$src_dir/src/libcroco/build.sh" "$desktop_libdir/libcroco-0.6.so.3"
      bash "$src_dir/src/gvc/build.sh" "$desktop_libdir/libgvc.so"
      bash "$src_dir/src/st/build.sh" "$desktop_libdir/libst-1.0.so" \
        "$mutter_libdir" "$src_dir/src/libcroco"
      bash "$src_dir/src/cdos-desktop-recovery/build.sh" \
        "$desktop_libdir/libcdos-desktop.so" "$mutter_libdir" "$found_desktop_libdir"

      compile_c "$stage/usr/bin/cdos-desktop" \
        -Wall -Wextra -Wno-unused-parameter -rdynamic \
        -- "$src_dir/src/cdos-desktop.c" \
           "$desktop_libdir/libcdos-desktop.so" \
           "$mutter_libdir/libmutter-6.so.0.0.0" \
           "$mutter_libdir/mutter-6/libmutter-clutter-6.so.0.0.0" \
        --pkg gio-2.0 atk-bridge-2.0 gtk+-3.0 \
        --ldflag -Wl,--allow-shlib-undefined "-Wl,-rpath,$desktop_rpath" -ldl
      ;;
    found-control-center)
      bash "$src_dir/src/build.sh" "$stage/usr/bin/found-control-center" \
        "$found_gtk_libdir" "$found_gtk_libdir"
      bash "$src_dir/src/search-provider/build.sh" \
        "$stage/usr/libexec/gnome-control-center-search-provider"
      build_c_executable "$src_dir/src/cc-remote-login-helper.c" \
        "$stage/usr/libexec/cc-remote-login-helper" gio-2.0
      build_c_executable "$src_dir/src/gnome-control-center-print-renderer.c" \
        "$stage/usr/libexec/gnome-control-center-print-renderer" gtk+-3.0 epoxy
      ;;
    vos-appstore)
      local app="$stage/usr/share/vos-appstore"
      build_cpp "$app/vos-package-action" "$src_dir/src/vos-package-action.cpp"
      build_cpp "$stage/usr/libexec/vos-install-shortcut" "$src_dir/src/install-shortcut.cpp"
      ln -sfn cdos-appstore.png "$stage/usr/share/pixmaps/vos-appstore.png"
      sh "$src_dir/src/build-qt.sh" "$app/vos-all-apps"
      chmod 0755 "$app/vos-all-apps" "$app/vos-package-action" "$app/vos-appstore.sh"
      ;;
    found-icon-theme)
      bash "$src_dir/src/build.sh" "$stage"
      ;;
  esac

  if [[ -f "$stage/symlinks.list" ]]; then
    while IFS=$'\t' read -r link_rel link_target; do
      [[ -z "$link_rel" ]] && continue
      mkdir -p "$stage/$(dirname "$link_rel")"
      ln -sfn "$link_target" "$stage/$link_rel"
    done < "$stage/symlinks.list"
    rm -f -- "$stage/symlinks.list"
  fi

  find "$stage" -type d -exec chmod 0755 {} +
  chmod 0755 "$stage/DEBIAN"
  local script
  for script in preinst postinst prerm postrm; do
    [[ -f "$stage/DEBIAN/$script" ]] && chmod 0755 "$stage/DEBIAN/$script"
  done
  local bin_dir
  for bin_dir in usr/bin usr/sbin usr/libexec; do
    [[ -d "$stage/$bin_dir" ]] && find "$stage/$bin_dir" -type f -exec chmod 0755 {} +
  done
  if [[ -d "$stage/etc/skel/Desktop" ]]; then
    find "$stage/etc/skel/Desktop" -type f \( -name '*.sh' -o -name '*.desktop' \) -exec chmod 0755 {} +
  fi

  "$dep_stage/finalize-stage" "$stage"

  local installed_kb
  installed_kb="$(compute_installed_size "$stage")"
  sed -i -e "s|^Installed-Size:.*|Installed-Size: $installed_kb|" "$stage/DEBIAN/control"

  (
    cd "$stage"
    local -a md5_dirs=()
    local d
    for d in usr etc; do
      [[ -d "$d" ]] && md5_dirs+=("$d")
    done
    if ((${#md5_dirs[@]} > 0)); then
      find "${md5_dirs[@]}" -type f -print0 | LC_ALL=C sort -z | xargs -0 -r md5sum > DEBIAN/md5sums
    fi
  )
  package_deb "$stage" "$out_deb"
  echo "Built $out_deb"
)

# 1. Stage-1 base libraries required by downstream packages
dep_stage=$(mktemp -d)
trap 'rm -rf -- "$dep_stage"' EXIT
nemo_extension="$dep_stage/libnemo-extension.so.1.4.0"
build_cpp "$dep_stage/finalize-stage" "$SRC_ROOT/finalize-stage.cpp"
for pkg in "${BASE_PACKAGES[@]}"; do
  build_pkg_archive "$pkg"
  dpkg-deb -x "$OUT_DIR/${PKG_DEB[$pkg]}" "$dep_stage/$pkg"
done
mutter_libdir="$dep_stage/libmutter-6-0/usr/lib/x86_64-linux-gnu"
found_desktop_libdir="$dep_stage/libfound-desktop-4/usr/lib/x86_64-linux-gnu"
found_gtk_libdir="$dep_stage/libfound-gtk3/usr/lib/x86_64-linux-gnu"

for pkg in "${PACKAGES[@]}"; do
  build_pkg_archive "$pkg"
done
