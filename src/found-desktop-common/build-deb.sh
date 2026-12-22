#!/usr/bin/env bash
set -euo pipefail

script_dir=$(cd "$(dirname "$0")" && pwd)
out_deb="${1:-/tmp/local-repo/found-desktop-common_4.0.5-m117+1nfs5_all.deb}"

stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT

cp -a "$script_dir/pkg/." "$stage/"
chmod 0755 "$stage/DEBIAN/postinst"
(cd "$stage" && find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum > DEBIAN/md5sums)
mkdir -p "$(dirname "$out_deb")"
dpkg-deb --root-owner-group --build "$stage" "$out_deb"
echo "Successfully built $out_deb from source."
