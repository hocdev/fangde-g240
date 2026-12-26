#!/usr/bin/env bash
# Check the staged VOS executables without touching system accounts or APT.
set -euo pipefail
root=$(realpath "$1")
tools=(
  usr/libexec/found-backgrounds usr/libexec/vos-install-shortcut
  usr/share/vos-appstore/vos-package-action usr/share/nemo/actions/myaction
  usr/bin/cdos-launcher usr/bin/found-systray-manager
  usr/bin/found-{accounts-manager,json-makepot,launcher-editor,locale,menu-editor}
  usr/bin/found-{monitors-switcher,screensaver-manager,user-face}
)
for tool in "${tools[@]}"; do
  if [[ ! -x "$root/$tool" || $(head -c4 "$root/$tool") != $'\x7fELF' ]]; then
    echo "Missing native executable: $tool" >&2
    exit 1
  fi
  if [[ $root == / ]]; then
    if ! libs=$(LC_ALL=C ldd "/$tool" 2>&1) || grep -q 'not found' <<< "$libs"; then
      printf 'Runtime dependency error in %s\n%s\n' "$tool" "$libs" >&2
      exit 1
    fi
  fi
done

if [[ -n ${2:-} ]]; then
  # Compare the installed payload with the exact files from the newly built packages.
  (cd "$root" && sha256sum "${tools[@]}" \
    usr/share/polkit-1/actions/{org.found.locale,org.vos.store}.policy \
    usr/share/nemo/actions/sample.nemo_action) > "$2"
fi

tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
export HOME="$tmp" XDG_DATA_HOME="$tmp/data" LC_ALL=C.UTF-8
"$root/usr/share/nemo/actions/myaction" "one two" three > args
test "$(tail -n2 args)" = $'one two\nthree'
rc=0
"$root/usr/share/vos-appstore/vos-package-action" invalid-action invalid-name || rc=$?
test "$rc" -eq 2
printf '%s\n' '{"sample":{"description":"Tiếng Việt","options":{"first":1,"ignored":"custom"}}}' >settings-schema.json
printf '%s\n' '_("JavaScript");' >example.js
"$root/usr/bin/found-json-makepot" -j messages
"$root/usr/bin/found-json-makepot" messages
grep -Fq 'msgid "Tiếng Việt"' messages.pot
grep -Fq 'msgid "JavaScript"' messages.pot
test "$(grep -Fc 'msgid "first"' messages.pot)" -eq 1
! grep -Fq 'msgid "ignored"' messages.pot || exit 1
msgfmt -o /dev/null messages.pot
echo "VOS native tool checks passed"
