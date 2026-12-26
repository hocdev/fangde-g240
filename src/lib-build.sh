#!/usr/bin/env bash
# Shared build and packaging helpers for VOS packages in src/.

VOS_JOBS="${VOS_JOBS:-$(nproc 2>/dev/null || echo 4)}"
export VOS_JOBS

# Shared by the C and C++ compilers.
readonly -a VOS_NATIVE_FLAGS=(
  -O2
  -fstack-protector-strong
  -D_FORTIFY_SOURCE=2
)

# Compile a C binary with pkg-config dependencies.
# Usage: compile_c <output> [--extra-cflag ...] -- <source...> [--pkg <pkg...>] [--ldflag <flag...>]
compile_c() {
  local output="$1"
  shift

  local -a extra_cflags=() sources=() pkgs=() extra_ldflags=()
  local mode="cflags"
  while (($# > 0)); do
    case "$1" in
      --) mode="sources" ;;
      --pkg) mode="pkgs" ;;
      --ldflag) mode="ldflags" ;;
      *)
        case "$mode" in
          cflags) extra_cflags+=("$1") ;;
          sources) sources+=("$1") ;;
          pkgs) pkgs+=("$1") ;;
          ldflags) extra_ldflags+=("$1") ;;
        esac
        ;;
    esac
    shift
  done

  local -a pkg_cflags=() pkg_libs=()
  if ((${#pkgs[@]} > 0)); then
    local flags
    flags=$(pkg-config --cflags "${pkgs[@]}") || return 1
    read -r -a pkg_cflags <<< "$flags"
    flags=$(pkg-config --libs "${pkgs[@]}") || return 1
    read -r -a pkg_libs <<< "$flags"
  fi

  mkdir -p "$(dirname "$output")"
  gcc -std=gnu11 "${VOS_NATIVE_FLAGS[@]}" "${extra_cflags[@]}" \
    "${pkg_cflags[@]}" "${sources[@]}" \
    -Wl,--as-needed "${pkg_libs[@]}" "${extra_ldflags[@]}" -o "$output"
}

# Shorthand for a single-file C executable with warnings enabled.
build_c_executable() {
  local source_file="$1"
  local executable="$2"
  shift 2
  compile_c "$executable" -Wall -Wextra -- "$source_file" --pkg "$@"
}

# Keep only English (en*) and Vietnamese (vi*) message catalogs to minimize ISO size.
prune_unused_locales() {
  local root="$1"
  local locale_dir="$root/usr/share/locale"
  [[ -d "$locale_dir" ]] || return 0

  local entry name
  for entry in "$locale_dir"/*; do
    [[ -e "$entry" || -L "$entry" ]] || continue
    name="$(basename "$entry")"
    case "$name" in
      en|en_*|vi|vi_*) ;;
      *) rm -rf -- "$entry" ;;
    esac
  done
  rmdir --ignore-fail-on-non-empty "$locale_dir" 2>/dev/null || true
}

build_cpp() {
  local output="$1" file="$2"
  shift 2
  mkdir -p "$(dirname "$output")"
  local -a flags=()
  if (( $# )); then
    local deps
    deps=$(pkg-config --cflags --libs "$@") || return 1
    read -ra flags <<< "$deps"
  fi
  g++ -std=c++17 "${VOS_NATIVE_FLAGS[@]}" -Wall -Wextra \
    "$file" -o "$output" "${flags[@]}"
}

# Compute Installed-Size in KiB for DEBIAN/control.
compute_installed_size() {
  local stage="$1"
  local -a size_dirs=()
  local d
  for d in usr etc lib var opt; do
    [[ -d "$stage/$d" ]] && size_dirs+=("$stage/$d")
  done
  if ((${#size_dirs[@]} > 0)); then
    du -sk "${size_dirs[@]}" | awk '{sum += $1} END {print sum}'
  else
    echo 0
  fi
}

# Build a .deb archive with normalized root ownership.
package_deb() {
  local stage="$1"
  local out_deb="$2"
  dpkg-deb --root-owner-group --build "$stage" "$out_deb"
}
