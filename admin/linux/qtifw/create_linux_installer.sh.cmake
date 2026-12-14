#!/bin/bash
set -euo pipefail

if [ "$#" -lt 3 ]; then
    echo "Usage: create_linux_installer.sh <qtifw_staging_dir> <appdir> <output_file> [binarycreator]"
    exit 1
fi

qtifw_staging="$1"
appdir="$2"
output_file="$3"
binarycreator="${4:-binarycreator}"

pkgid="@APPLICATION_REV_DOMAIN@"
work_dir=$(mktemp -d)
trap 'rm -rf "$work_dir"' EXIT

mkdir -p "$work_dir/packages/$pkgid/data"
cp -a "$appdir/usr/." "$work_dir/packages/$pkgid/data/"
rm -f "$work_dir/packages/$pkgid/data/bin/launcher"

cp -a "$qtifw_staging/packages/$pkgid/data/." "$work_dir/packages/$pkgid/data/"
mkdir -p "$work_dir/packages/$pkgid/meta"
cp -a "$qtifw_staging/packages/$pkgid/meta/." "$work_dir/packages/$pkgid/meta/"
chmod 755 "$work_dir/packages/$pkgid/data/libexec/"*.sh

"$binarycreator" --offline-only \
    -c "$qtifw_staging/config.xml" \
    -p "$work_dir/packages" \
    "$output_file"
