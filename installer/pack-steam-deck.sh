#!/bin/bash
# Builds the installer for the Steam Deck: pack-steam-deck.sh VERSION wolf3dport.exe wolf3dport-helper OUTPUT
# The helper comes from build-helper.sh.
set -e
source=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "${work:?}"' EXIT
mkdir "$work/files"
cp "$2" "$work/files/wolf3dport.exe"
cp "$3" "$work/files/wolf3dport-helper"
cp "$source/../license-gpl.txt" "$work/files/wolf3dport-license.txt"
cp "$source"/../dist/*.ico "$work/files/"
chmod 755 "$work/files"/*
tar -C "$work/files" --sort=name --owner=0 --group=0 --mtime=@0 -cf - . | gzip -9n > "$work/program.tar.gz"
sum=$(sha256sum < "$work/program.tar.gz" | cut -d' ' -f1)
sed "s/@VERSION@/$1/; s/@SUM@/$sum/" "$source/steam-deck.sh" | cat - "$work/program.tar.gz" > "$4"
chmod +x "$4"
