#!/bin/bash
# Wolfenstein 3D Classic Redux for the Steam Deck, Copyright (C) 2026 wierucha, GPL-2.0
#
# Puts the port into the Steam versions of Wolfenstein 3D and Spear of Destiny, in every Steam library,
# or puts the original back. The program is packed at the end of this file, see pack-steam-deck.sh.
#
# Without windows: --install or --restore, and --nosaves to leave the saves of the DOS version alone.

NAME="Wolfenstein 3D Classic Redux"
VERSION="@VERSION@"
SUM="@SUM@"

mode="" silent="" import=1
for arg in "$@"; do
    case "$arg" in
        --install) mode=install silent=1 ;;
        --restore) mode=restore silent=1 ;;
        --nosaves) import="" ;;
        *) echo "Options: --install, --restore, --nosaves"; exit 1 ;;
    esac
done

ui=text
if [ -z "$silent" ]; then
    if command -v kdialog >/dev/null; then ui=kdialog
    elif command -v zenity >/dev/null; then ui=zenity
    fi
fi

message () {
    case $ui in
        kdialog) kdialog --title "$NAME" --msgbox "$1" ;;
        zenity) zenity --info --no-markup --title "$NAME" --text "$1" ;;
        *) echo "$1" ;;
    esac
}

fail () {
    case $ui in
        kdialog) kdialog --title "$NAME" --error "$1" ;;
        zenity) zenity --error --no-markup --title "$NAME" --text "$1" ;;
        *) echo "$1" >&2 ;;
    esac
    exit 1
}

# question, yes, no
ask () {
    case $ui in
        kdialog) kdialog --title "$NAME" --yes-label "$2" --no-label "$3" --yesno "$1" ;;
        zenity) zenity --question --no-markup --title "$NAME" --ok-label "$2" --cancel-label "$3" --text "$1" ;;
        *) local answer; read -r -p "$1 [y/n] " answer; [ "$answer" = y ] || [ "$answer" = Y ] ;;
    esac
}

# Prints the path of a file or folder, the case of the name does not matter
entry () {
    [ -d "$1" ] && find "$1/" -maxdepth 1 -iname "$2" -print -quit | sed 's#//*#/#g'
}

is_port () { grep -aqF "$NAME" "$1"; }

# All Steam libraries, also the ones on SD cards
libraries () {
    local root
    for root in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.steam/root" \
                "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"; do
        [ -d "$root" ] || continue
        echo "$root"
        cat "$root/steamapps/libraryfolders.vdf" "$root/config/libraryfolders.vdf" 2>/dev/null \
            | sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"[[:space:]]*\r*$/\1/p' | sed 's/\\\\/\\/g'
    done | while IFS= read -r root; do
        [ -d "$root/steamapps/common" ] && readlink -f "$root/steamapps/common"
    done | sort -u
}

# One line for each game: folder of the program | name of the program | kept original | folder of the data | extension | name
games () {
    local common game base dir
    while IFS= read -r common; do
        game=$(entry "$common" "Wolfenstein 3D"); base=$(entry "$game" base); dir=$(entry "$game" DOSBox)
        if [ -n "$dir" ] && [ -n "$(entry "$base" VSWAP.WL6)" ] \
            && [ -n "$(entry "$dir" Launcher.exe)$(entry "$dir" Launcher-original.exe)" ]; then
            echo "$dir|Launcher.exe|Launcher-original.exe|$base|WL6|Wolfenstein 3D"
        fi
        game=$(entry "$common" "Spear of Destiny"); base=$(entry "$game" base)
        if [ -n "$base" ] && [ -n "$(entry "$base" VSWAP.SOD)" ] \
            && [ -n "$(entry "$base" dosbox.exe)$(entry "$base" dosbox-original.exe)" ]; then
            echo "$base|dosbox.exe|dosbox-original.exe|$base|SOD|Spear of Destiny"
        fi
    done < <(libraries)
}

# Copies a file over another one. The old one stays until the new one is complete, also without power or room.
replace () {
    if cp -f "$1" "$2.new" && chmod 755 "$2.new" && sync "$2.new" && mv -f "$2.new" "$2"; then
        return 0
    fi
    rm -f "$2.new"
    return 1
}

# Steam starts the launcher of Wolfenstein 3D and the DOSBox of Spear of Destiny, the port takes their places.
install_game () {
    local target original=$1/$3
    rm -f "$1/importsaves"
    target=$(entry "$1" "$2")
    # Steam puts the original back sometimes, it is kept again then
    if [ -n "$target" ] && ! is_port "$target"; then
        replace "$target" "$original" || return 1
    fi
    [ -n "$target" ] || target=$1/$2
    replace "$work/wolf3dport.exe" "$target" || return 1
    cp -f "$work/wolf3dport-license.txt" "$1/" || return 1
    if [ -n "$import" ] && has_saves "$1" "$4" "$5"; then
        : > "$1/importsaves"
    fi
}

restore_game () {
    local target original
    target=$(entry "$1" "$2"); original=$(entry "$1" "$3")
    rm -f "$1/importsaves" "$1/wolf3dport-license.txt" "$1"/*.exe.new
    [ -n "$target" ] && ! is_port "$target" && { rm -f "$1/$3"; return 0; }
    [ -n "$original" ] || return 1
    mv -f "$original" "${target:-$1/$2}"
}

# Are there saves of the DOS version that were not imported yet?
has_saves () { [ ! -e "$1/saves/imported.txt" ] && [ -n "$(entry "$2" "SAVEGAM?.$3")" ]; }

list=$(games)
[ -n "$list" ] || fail "Wolfenstein 3D was not found.

Install it in Steam first, then open this installer again. If it is on an SD card, put the card in."

names=$(cut -d'|' -f6 <<< "$list" | sort -u)
names=${names//$'\n'/ and }
installed="" saves=""
while IFS='|' read -r dir program original data ext name; do
    target=$(entry "$dir" "$program")
    [ -n "$target" ] && is_port "$target" && installed=1
    has_saves "$dir" "$data" "$ext" && saves=1
done <<< "$list"

if [ -z "$mode" ]; then
    if [ -n "$installed" ]; then
        text="$NAME is installed for $names. What do you want to do?"
        case $ui in
            kdialog) mode=$(kdialog --title "$NAME" --menu "$text" install "Install version $VERSION" restore "Go back to the original") ;;
            zenity) mode=$(zenity --list --title "$NAME" --text "$text" --hide-header --hide-column 1 --print-column 1 \
                        --width 500 --height 260 --column a --column b install "Install version $VERSION" restore "Go back to the original") ;;
            *) read -r -p "$text [install/restore] " mode ;;
        esac
    else
        ask "Found $names. Install $NAME $VERSION?

This version for the Steam Deck is experimental. You can go back to the original with this installer." Install Cancel && mode=install
    fi
    [ "$mode" = install ] || [ "$mode" = restore ] || exit 0
    if [ "$mode" = install ] && [ -n "$saves" ]; then
        ask "There are saved games of the original. Import them?

The old files stay as they are." Import "Do not import" || import=""
    fi
fi

if [ "$mode" = restore ]; then
    bad=""
    while IFS='|' read -r dir program original data ext name; do
        restore_game "$dir" "$program" "$original" || bad="$bad$name
"
    done <<< "$list"
    [ -z "$bad" ] || fail "The original program is missing for:

$bad
Steam can get it back: open the properties of the game, Installed Files, Verify integrity of game files."
    message "The original is back. The saved games of $NAME were kept."
    exit 0
fi

work=$(mktemp -d) || fail "There is no room for temporary files."
trap 'rm -rf "$work"' EXIT
tail -n +$(($(grep -an -m1 '^__PROGRAM__$' "$0" | cut -d: -f1) + 1)) "$0" > "$work/program.tar.gz"
if [ "$(sha256sum < "$work/program.tar.gz" | cut -d' ' -f1)" != "$SUM" ] || ! tar -xzf "$work/program.tar.gz" -C "$work"; then
    fail "This file is damaged. Download it again."
fi

while IFS='|' read -r dir program original data ext name; do
    install_game "$dir" "$program" "$original" "$data" "$ext" \
        || fail "$name could not be changed. Is there enough room, and is the SD card writable?

$dir"
done <<< "$list"

message "$NAME $VERSION is installed. Go back to Gaming Mode and press Play as always.

If the buttons do not work: choose the controller icon next to Play, then the current layout, Templates, Gamepad With Joystick Trackpad.

If Steam repairs or updates the game and the original is back, open this installer again."
exit 0
__PROGRAM__
