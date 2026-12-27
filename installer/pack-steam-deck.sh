#!/bin/bash
# Builds the installer for the Steam Deck: pack-steam-deck.sh VERSION wolf3dport.exe OUTPUT
set -e
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$2" "$work/wolf3dport.exe"
cp ../license-gpl.txt "$work/wolf3dport-license.txt"
tar -C "$work" --owner=0 --group=0 --mtime=@0 -cf - wolf3dport.exe wolf3dport-license.txt | gzip -9n > "$work/program.tar.gz"
sum=$(sha256sum < "$work/program.tar.gz" | cut -d' ' -f1)
sed "s/@VERSION@/$1/; s/@SUM@/$sum/" steam-deck.sh | cat - "$work/program.tar.gz" > "$3"
chmod +x "$3"
