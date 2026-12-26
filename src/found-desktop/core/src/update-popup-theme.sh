#!/usr/bin/env bash
set -euo pipefail

resource=$(realpath "$1")
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
cd "$scratch"

gresource list "$resource" > paths
printf '<gresources><gresource prefix="/">\n' > theme.xml
while IFS= read -r path; do
    file=${path#/}
    mkdir -p "$(dirname "$file")"
    gresource extract "$resource" "$path" > "$file"
    printf '<file>%s</file>\n' "$file" >> theme.xml
done < paths
printf '</gresource></gresources>\n' >> theme.xml

# The shell resolves this legacy GTK color after applying the stylesheet.
sed -i '/^\.popup-menu-item:active[[:space:]]*{/,/^}/ {
    /-gtk-background-color:/d
}' org/cdos/desktop/theme/style.css
glib-compile-resources --target=theme.gresource theme.xml
install -m 0644 theme.gresource "$resource"
