#!/usr/bin/env bash
set -euo pipefail

sources=$(cd "$(dirname "$0")" && pwd)
target=$1
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

printf '#define GETTEXT_PACKAGE "found-control-center-2.0"\n' >"$work/config.h"
gdbus-codegen --generate-c-code "$work/cc-shell-search-provider-generated" \
  --interface-prefix org.gnome. --c-namespace Cc "$sources/org.gnome.ShellSearchProvider2.xml"

source "$sources/../../../../lib-build.sh"
compile_c "$work/provider" -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations \
  -DGNOMELOCALEDIR='"/usr/share/locale"' \
  -ffile-prefix-map="$sources"=. -ffile-prefix-map="$work"=. \
  -I"$sources" -I"$work" -- \
  "$sources/cc-search-provider.c" "$sources/control-center-search-provider.c" \
  "$sources/cc-util.c" "$sources/shell/cc-panel-loader.c" "$sources/shell/cc-shell-model.c" \
  "$work/cc-shell-search-provider-generated.c" \
  --pkg gtk+-3.0 gio-unix-2.0 libselinux
install -D -s -m 755 "$work/provider" "$target"
