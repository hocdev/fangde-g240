#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STAGE_DIR="$1"

tar -xJf "$SCRIPT_DIR/icons.tar.xz" -C "$STAGE_DIR"

# Use the original status glyphs as masks without changing the dark theme.
panel="$STAGE_DIR/usr/share/found-desktop/light-panel"
mkdir -p "$panel"
for icon in "$STAGE_DIR"/usr/share/icons/Found/status/24/found-{audio-volume,network,notifications,power,battery,bluetooth}*.png; do
    [[ -f "$icon" ]] || continue
    name=${icon##*/}
    cat > "$panel/${name%.png}.svg" <<EOF
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="24" height="24">
  <mask id="m"><image width="24" height="24" xlink:href="data:image/png;base64,$(base64 -w0 "$icon")"/></mask>
  <rect width="24" height="24" fill="#152638" mask="url(#m)"/>
</svg>
EOF
done
for name in found-audio-volume-high found-network-wired found-notifications-empty; do
    test -s "$panel/$name.svg"
done

mkdir -p "$STAGE_DIR/usr/share/doc/found-icon-theme"
gzip -9n -c "$SCRIPT_DIR/changelog.Debian" > "$STAGE_DIR/usr/share/doc/found-icon-theme/changelog.Debian.gz"
