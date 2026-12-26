#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STAGE_DIR="$1"
icons="$STAGE_DIR/usr/share/icons"

tar -xJf "$SCRIPT_DIR/icons.tar.xz" -C "$STAGE_DIR"
for theme in Found FoundDark; do
    bash "$SCRIPT_DIR/standard-icons.sh" "$icons/$theme"
done

# Replace individual files without modifying other hard links from the archive.
cp -R --remove-destination "$SCRIPT_DIR/launchers/." "$icons/"
panel="$STAGE_DIR/usr/share/found-desktop/light-panel"
install -d "$panel"
install -m 0644 "$SCRIPT_DIR"/light-panel/*.png "$panel/"
ln -f "$panel/found-workspaces.png" "$panel/found-workspaces-hover.png"

mkdir -p "$STAGE_DIR/usr/share/doc/found-icon-theme"
gzip -9n -c "$SCRIPT_DIR/changelog.Debian" > "$STAGE_DIR/usr/share/doc/found-icon-theme/changelog.Debian.gz"
