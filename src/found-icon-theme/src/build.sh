#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STAGE_DIR="$1"

PYTHONDONTWRITEBYTECODE=1 python3 "$SCRIPT_DIR/generate.py" "$STAGE_DIR" --workers "${VOS_JOBS:-4}"

mkdir -p "$STAGE_DIR/usr/share/doc/found-icon-theme"
gzip -9n -c "$SCRIPT_DIR/changelog.Debian" > "$STAGE_DIR/usr/share/doc/found-icon-theme/changelog.Debian.gz"

if command -v gtk-update-icon-cache >/dev/null 2>&1; then
  gtk-update-icon-cache --force --index-only "$STAGE_DIR/usr/share/icons/Found"
  gtk-update-icon-cache --force --index-only "$STAGE_DIR/usr/share/icons/FoundDark"
fi
