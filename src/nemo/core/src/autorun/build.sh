#!/usr/bin/env bash
set -euo pipefail
sources="$(cd "$(dirname "$0")" && pwd)"
output="$1"
source "$sources/../../../../lib-build.sh"
compile_c "$output" -Wno-deprecated-declarations \
    -rdynamic -Wl,-rpath,'$ORIGIN/../libnemo-extension' -I"$sources" \
    -- "$sources/nemo-autorun-software.c" \
    "$sources/libnemo-private/nemo-icon-info.c" "$sources/libnemo-private/nemo-default-file-icon.c" \
    --pkg gtk+-3.0
