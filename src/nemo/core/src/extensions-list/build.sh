#!/usr/bin/env bash
set -euo pipefail
source_dir="$(cd "$(dirname "$0")" && pwd)"
output="$1"
extension_source="$2"
extension="$3"
source "$source_dir/../../../../lib-build.sh"
compile_c "$output" \
    -Wall -Wextra -Wno-unused-parameter -rdynamic -I"$source_dir" -I"$extension_source" \
    -DG_LOG_DOMAIN='"Nemo"' -DNEMO_EXTENSIONDIR='"/usr/lib/x86_64-linux-gnu/nemo/extensions-3.0"' \
    -Wl,-rpath,'$ORIGIN/../libnemo-extension' \
    -- "$source_dir/nemo-extensions-list.c" "$source_dir/nemo-module-type.c" "$extension" \
    --pkg gmodule-2.0 gio-2.0
