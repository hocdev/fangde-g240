#!/usr/bin/env bash
set -euo pipefail

# Match Nemo's standard zoom without enlarging 48px artwork.
source_theme=$1
target_theme=$1
output="$target_theme/places/56"
mkdir -p "$output"
for name in computer desktop user-desktop user-home user-trash user-trash-full folder \
            folder-{documents,download,downloads,images,music,open,pictures,publicshare,templates,video,videos}; do
    for size in 256 128; do
        icon="$source_theme/places/$size/$name.png"
        [[ -f "$icon" ]] || continue
        gdk-pixbuf-thumbnailer -s 56 "$icon" "$output/$name.png"
        break
    done
done
test -s "$output/folder-documents.png"
if ! grep -q '^\[places/56\]' "$target_theme/index.theme"; then
    sed -i '/^Directories=/s/$/,places\/56/' "$target_theme/index.theme"
    printf '\n[places/56]\nSize=56\nContext=Places\nType=Fixed\n' >> "$target_theme/index.theme"
fi

# Desktop launchers use the same 56px grid. Keep exact aliases as hard links.
mkdir -p "$target_theme/apps/56"
declare -A rendered=()
for icon in "$source_theme"/apps/128/*.png; do
    dest="$target_theme/apps/56/${icon##*/}"
    inode=$(stat -c %i "$icon")
    if [[ -n "${rendered[$inode]:-}" ]]; then
        ln -f "${rendered[$inode]}" "$dest"
    else
        gdk-pixbuf-thumbnailer -s 56 "$icon" "$dest"
        rendered[$inode]=$dest
    fi
done
if ! grep -q '^\[apps/56\]' "$target_theme/index.theme"; then
    sed -i '/^Directories=/s/$/,apps\/56/' "$target_theme/index.theme"
    printf '\n[apps/56]\nSize=56\nContext=Applications\nType=Fixed\n' >> "$target_theme/index.theme"
fi
