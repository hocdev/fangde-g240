#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STAGE_DIR="$1"

tar -xJf "$SCRIPT_DIR/icons.tar.xz" -C "$STAGE_DIR"

mkdir -p "$STAGE_DIR/usr/share/doc/found-icon-theme"
gzip -9n -c "$SCRIPT_DIR/changelog.Debian" > "$STAGE_DIR/usr/share/doc/found-icon-theme/changelog.Debian.gz"
