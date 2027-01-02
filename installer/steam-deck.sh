#!/bin/bash
# Wolfenstein 3D Classic Redux for the Steam Deck, Copyright (C) 2026 wierucha, GPL-2.0
#
# The same setup as installer.nsi, with the same pages, texts and names. It finds Wolfenstein 3D and Spear of Destiny in the
# Steam libraries by itself. For every other version the player chooses a folder. The helper looks for games there and copies
# the files that are needed, it is built from the same code as the program, see build-helper.sh. The program and the helper
# are packed at the end of this file, see pack-steam-deck.sh.
#
# Instead of the shortcuts of Windows, games that are not in Steam get an entry in the Steam library. Without it nobody could
# start them in Gaming Mode.
#
# Without windows: --install (the games in Steam, and the new version for everything that is installed), --restore (the original
# games in Steam), --uninstall (everything), --nosaves to leave the saves of the DOS version alone, and --deletesaves to delete
# the saved games and settings of the port.
#
# ${name:?} stops the script if a variable is empty, so nothing can be deleted in a wrong folder.

NAME="Wolfenstein 3D Classic Redux"
SPEARNAME="Spear of Destiny Classic Redux"
VERSION="@VERSION@"
SUM="@SUM@"
BACKUP="Steam version backup.zip"
OLDBACKUP="Old Steam version backup.zip"
NEWGAME="wolf3dport-new"
MARKER="wolf3dport-game.ini"
LIST="${XDG_DATA_HOME:-${HOME:?}/.local/share}/wolfenstein-3d-classic-redux/installed.txt"

VERIFY="open the game's Properties in Steam, go to Installed Files, and select Verify integrity of game files."

mode="" silent="" import=1 delete="" music=1
for arg in "$@"; do
    case "$arg" in
        --install) mode=install silent=1 ;;
        --restore) mode=restore silent=1 ;;
        --uninstall) mode=uninstall silent=1 ;;
        --nosaves) import="" ;;
        --deletesaves) delete=1 ;;
        *) echo "Options: --install, --restore, --uninstall, --nosaves, --deletesaves"; exit 1 ;;
    esac
done

# ---------------------------------------------------------------------------
# Windows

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
        *) printf '%s\n\n' "$1" ;;
    esac
}

problem () {
    case $ui in
        kdialog) kdialog --title "$NAME" --error "$1" ;;
        zenity) zenity --error --no-markup --title "$NAME" --text "$1" ;;
        *) printf '%s\n\n' "$1" >&2 ;;
    esac
}

fail () {
    problem "$1"
    exit 1
}

# question, yes, no
ask () {
    local answer
    case $ui in
        kdialog) kdialog --title "$NAME" --yes-label "$2" --no-label "$3" --yesno "$1" ;;
        zenity) zenity --question --no-markup --title "$NAME" --ok-label "$2" --cancel-label "$3" --text "$1" ;;
        *) read -r -p "$1

y = $2, n = $3: " answer; [ "$answer" = y ] || [ "$answer" = Y ] ;;
    esac
}

# question, first answer, second answer. Prints 1, 2 or nothing if it was canceled. Enter is the first one.
ask_two () {
    local answer
    case $ui in
        kdialog)
            kdialog --title "$NAME" --yes-label "$2" --no-label "$3" --yesnocancel "$1" >/dev/null
            case $? in
                0) echo 1 ;;
                1) echo 2 ;;
            esac ;;
        zenity)
            if answer=$(zenity --question --no-markup --title "$NAME" --ok-label "$2" --cancel-label Cancel \
                    --extra-button "$3" --text "$1"); then echo 1
            elif [ "$answer" = "$3" ]; then echo 2
            fi ;;
        *)
            read -r -p "$1

1 = $2, 2 = $3: " answer
            case $answer in
                1|2) echo "$answer" ;;
            esac ;;
    esac
}

# The lists of zenity read some letters as commands
plain () { sed 's/&/\&amp;/g; s/</\&lt;/g; s/>/\&gt;/g' <<< "$1"; }

# The lists of kdialog are as wide as the text above them, and it does not wrap. An empty line with hard spaces makes them
# all wide enough for the names of the games.
wide () { fold -s -w 84 <<< "$1" | awk -v space="$(printf '\302\240%.0s' {1..170})" '!done && $0 == "" { $0 = space; done = 1 } 1'; }

# question, then a key and a text for each line. Prints the key of the chosen line, nothing if it was canceled.
menu () {
    local question=$1 i answer
    shift
    case $ui in
        kdialog) kdialog --title "$NAME" --menu "$(wide "$question")" "$@" ;;
        zenity) zenity --list --title "$NAME" --text "$(plain "$question")" --hide-header --hide-column 1 --print-column 1 \
                    --width 620 --height 560 --column a --column b "$@" ;;
        *) echo "$question" >&2
           for ((i = 1; i < $#; i += 2)); do echo "${!i} = ${*:i+1:1}" >&2; done
           read -r answer; echo "$answer" ;;
    esac
}

# question, then a key, a text and on or off for each line. Prints the chosen keys. Fails if it was canceled.
choose () {
    local question=$1 chosen items=()
    shift
    while [ $# -gt 0 ]; do
        case "$ui$3" in
            kdialog*) items+=("$1" "$2" "$3") ;;
            zenityon) items+=(TRUE "$1" "$2") ;;
            zenityoff) items+=(FALSE "$1" "$2") ;;
            *) items+=("$1" "$2") ;;
        esac
        shift 3
    done
    while :; do
        case $ui in
            kdialog) chosen=$(kdialog --title "$NAME" --separate-output --checklist "$(wide "$question")" "${items[@]}") || return 1 ;;
            zenity) chosen=$(zenity --list --checklist --title "$NAME" --text "$(plain "$question")" --hide-header --hide-column 2 \
                        --print-column 2 --separator $'\n' --width 620 --height 420 --column a --column b --column c "${items[@]}") || return 1 ;;
            *) chosen=$(menu "$question (several with a space between them)" "${items[@]}" | tr ' ' '\n') ;;
        esac
        if [ -n "$chosen" ]; then
            echo "$chosen"
            return 0
        fi
        message "Choose at least one game." >&2
    done
}

# text, first folder. Prints the chosen folder.
folder () {
    local answer
    case $ui in
        kdialog) kdialog --title "$1" --getexistingdirectory "$2" ;;
        zenity) zenity --file-selection --directory --title "$1" --filename "$2/" ;;
        *) read -r -p "$1 " answer; echo "$answer" ;;
    esac
}

busy () {
    [ "$ui" != kdialog ] || (kdialog --title "$NAME" --passivepopup "$1" 4 >/dev/null 2>&1 &)
}

# ---------------------------------------------------------------------------
# Files

# Prints the path of a file or folder, the case of the name does not matter
entry () {
    [ -d "$1" ] && find "$1/" -maxdepth 1 -iname "$2" -print -quit | sed 's#//*#/#g'
}

is_port () { [ -f "$1" ] && grep -aqF "$NAME" "$1"; }

# The version of the port in this file
port_version () { grep -aoE "$NAME [0-9]+\.[0-9]+\.[0-9]+" "$1" | head -n 1 | sed 's/.* //'; }

older () { [ "$1" != "$2" ] && [ "$(printf '%s\n%s\n' "$1" "$2" | sort -V | head -n 1)" = "$1" ]; }

# file, section, key
ini () {
    awk -v section="[$2]" -v key="$3=" '{ sub(/\r$/, "") } /^\[/ { inside = $0 == section; next }
        inside && index($0, key) == 1 { print substr($0, length(key) + 1); exit }' "$1" 2>/dev/null
}

placed_name () { ini "$1/$MARKER" game name; }

# Removes empty folders
tidy () { rmdir "$@" 2>/dev/null; return 0; }

# Copies a file over another one. The old one stays until the new one is complete, also without power or room.
replace () {
    if cp -f "$1" "$2.new" && chmod 755 "$2.new" && sync "$2.new" && mv -f "$2.new" "$2"; then
        return 0
    fi
    rm -f "${2:?}.new"
    return 1
}

# A running game must not be changed. Returns 1 if the player gives up.
not_running () {
    while grep -qizxE '[^[:cntrl:]]*(DOSBox[/\\]Launcher|[/\\]base[/\\]dosbox|[/\\]wolf3dport)\.exe' /proc/[0-9]*/cmdline 2>/dev/null; do
        [ -z "$silent" ] || return 1
        ask "The game is still running, or its folder is in use. Close the game and click Retry." Retry Cancel || return 1
    done
}

# ---------------------------------------------------------------------------
# What is there

steam_roots () {
    local root
    for root in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.steam/root" \
                "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"; do
        [ -d "$root" ] && readlink -f "$root"
    done | awk '!seen[$0]++'
}

# All Steam libraries, also the ones on SD cards
libraries () {
    local root
    steam_roots | while IFS= read -r root; do
        echo "$root"
        cat "$root/steamapps/libraryfolders.vdf" "$root/config/libraryfolders.vdf" 2>/dev/null \
            | sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"[[:space:]]*\r*$/\1/p' | sed 's/\\\\/\\/g'
    done | while IFS= read -r root; do
        [ -d "$root/steamapps/common" ] && readlink -f "$root/steamapps"
    done | awk '!seen[$0]++'
}

# W = Wolfenstein 3D, S = Spear of Destiny. The mode is steam, or own for the first mission of Spear of Destiny that comes
# with Wolfenstein 3D. It is empty if there is none.
declare -A Mode Steam Source ProgDir Program Original Kind Wanted Pick Title AppId
Title[W]="Wolfenstein 3D"; Title[S]="Spear of Destiny"
Program[W]=Launcher.exe; Program[S]=dosbox.exe
Original[W]=Launcher-original.exe; Original[S]=dosbox-original.exe
Kind[W]=wl6; Kind[S]=sod
AppId[W]=2270; AppId[S]=9000

find_steam () {
    local which library dir base prog pass
    for pass in 1 2; do
        while IFS= read -r library; do
            for which in W S; do
                [ -z "${Mode[$which]}" ] || continue
                # A game that was moved leaves files in the old library
                [ $pass = 2 ] || [ -f "$library/appmanifest_${AppId[$which]}.acf" ] || continue
                dir=$(entry "$library/common" "${Title[$which]}"); base=$(entry "$dir" base)
                prog=$base
                [ $which = S ] || prog=$(entry "$dir" DOSBox)
                [ -n "$prog" ] || continue
                [ -n "$(entry "$prog" "${Program[$which]}")$(entry "$prog" "${Original[$which]}")" ] || [ -f "$prog/$MARKER" ] || continue
                [ -n "$(entry "$base" "VSWAP.${Kind[$which]}")" ] || [ -f "$dir/$BACKUP" ] || [ -f "$prog/$MARKER" ] || continue
                Mode[$which]=steam; Steam[$which]=$dir; ProgDir[$which]=$prog; Source[$which]=$dir/base
            done
        done < <(libraries)
    done
    # Spear of Destiny is not sold in Steam any more, but Wolfenstein 3D comes with its first mission
    if [ "${Mode[W]}" = steam ] && [ -z "${Mode[S]}" ]; then
        dir=$(entry "$(entry "${Steam[W]}" base)" m1)
        if [ -n "$(entry "$dir" VSWAP.SOD)" ] && [ -n "$(entry "$dir" VGAGRAPH.SOD)" ]; then
            Mode[S]=own; Source[S]=$dir
        fi
    fi
}

# All installed games: name, folder of the program, W or S for the ones in Steam, version
InstName=() InstDir=() InstWhich=() InstVersion=()
find_installed () {
    local which name file dir
    InstName=() InstDir=() InstWhich=() InstVersion=()
    for which in W S; do
        [ "${Mode[$which]}" = steam ] || continue
        file=$(entry "${ProgDir[$which]}" "${Program[$which]}")
        # Steam puts its own program back sometimes
        is_port "$file" || [ -f "${ProgDir[$which]}/wolf3dport-license.txt" ] || continue
        name=$(placed_name "${ProgDir[$which]}")
        InstName+=("${name:-${Title[$which]} Classic Redux}")
        InstDir+=("${ProgDir[$which]}"); InstWhich+=("$which"); InstVersion+=("$(is_port "$file" && port_version "$file")")
    done
    [ -f "$LIST" ] || return 0
    while IFS= read -r dir; do
        is_port "$dir/wolf3dport.exe" || continue
        InstName+=("${dir##*/}"); InstDir+=("$dir"); InstWhich+=(""); InstVersion+=("$(port_version "$dir/wolf3dport.exe")")
    done < "$LIST"
}

# The folder of an installed game that is not in Steam
own_folder () {
    local i
    for i in "${!InstName[@]}"; do
        [ -z "${InstWhich[i]}" ] && [ "${InstName[i]}" = "$1" ] && echo "${InstDir[i]}" && return
    done
}

remember () {
    mkdir -p "${LIST%/*}" && { grep -vxF "$1" "$LIST" 2>/dev/null; echo "$1"; } > "$LIST.new" && mv -f "$LIST.new" "$LIST"
}

forget () {
    [ -f "$LIST" ] || return 0
    grep -vxF "$1" "$LIST" > "$LIST.new"
    if [ -s "$LIST.new" ]; then
        mv -f "$LIST.new" "$LIST"
    else
        rm -f "${LIST:?}.new" "${LIST:?}"
        tidy "${LIST%/*}"
    fi
}

# ---------------------------------------------------------------------------
# Install

unpack () {
    local other
    [ -z "$work" ] || return 0
    work=$(mktemp -d) || fail "There isn't enough room for temporary files."
    trap 'rm -rf "${work:?}"' EXIT
    tail -n +$(($(grep -an -m1 '^__PROGRAM__$' "$0" | cut -d: -f1) + 1)) "$0" > "$work/program.tar.gz"
    if [ "$(sha256sum < "$work/program.tar.gz" | cut -d' ' -f1)" != "$SUM" ] || ! tar -xzf "$work/program.tar.gz" -C "$work"; then
        fail "This file is damaged. Please download it again."
    fi
    # Some systems do not allow programs in the folder for temporary files
    if ! "$work/wolf3dport-helper" --version >/dev/null 2>&1; then
        mkdir -p "$HOME/.cache"
        other=$(mktemp -d "$HOME/.cache/classic-redux-XXXXXX") && cp "$work"/* "$other/" && rm -rf "${work:?}" && work=$other
    fi
}

helper () { "$work/wolf3dport-helper" "$@" >/dev/null 2>&1; }

config_error () {
    problem "The Steam version's files couldn't be changed. $1 was not installed.

Close the game if it's still running, and make sure there's enough free space and that the SD card isn't write-protected."
}

# folder of the program, its name, name for the original. Steam starts the launcher of Wolfenstein 3D and the DOSBox of Spear of
# Destiny, the port takes their places.
put_program () {
    local target
    target=$(entry "$1" "$2")
    # Steam puts the original back sometimes, it is kept again then
    if [ -n "$3" ] && [ -n "$target" ] && ! is_port "$target"; then
        replace "$target" "$1/$3" || return 1
    fi
    replace "$work/wolf3dport.exe" "${target:-$1/$2}" && cp -f "$work/wolf3dport-license.txt" "$1/"
}

# Another version in the place of the one in Steam has its name in wolf3dport-game.ini. Its saved games stay in a folder with
# its name when it goes.
remove_placed () {
    local prog=${1:?} name
    name=$(placed_name "$prog")
    [ -n "$name" ] || return 0
    tidy "$prog/saves"
    if [ -d "$prog/saves of $name" ] && [ -d "$prog/saves" ]; then
        cp -f "$prog/saves"/* "$prog/saves of $name/" && rm -rf "${prog:?}/saves"
    elif [ -d "$prog/saves" ]; then
        mv "$prog/saves" "$prog/saves of $name"
    fi
    rm -rf "${prog:?}/game"
    rm -f "${prog:?}/Music"/Song* "${prog:?}/${MARKER:?}" "${prog:?}/importsaves"
    tidy "$prog/Music"
}

# folder in Steam, the name of the old version
restore_steam () {
    if [ -f "$1/$BACKUP" ]; then
        if helper --restore "$1" "$1/$BACKUP"; then
            rm -f "${1:?}/${BACKUP:?}"
            return 0
        fi
    elif [ -z "$2" ] || [ -n "$(entry "$1/base" 'VSWAP.*')" ]; then
        return 0
    fi
    problem "The Steam version's files couldn't be restored from the backup. In Steam, open the game's Properties, go to Installed Files, and select Verify integrity of game files."
    return 1
}

# The original program comes back
restore_program () {
    local target original
    target=$(entry "$1" "$2"); original=$(entry "$1" "$3")
    if [ -n "$target" ] && ! is_port "$target"; then
        rm -f "${1:?}/${3:?}"
    elif [ -n "$original" ]; then
        mv -f "$original" "${target:-$1/$2}"
    fi
}

# The backup did not work once and Steam has brought the files back
check_backup () {
    if [ -f "$1/$BACKUP" ] && [ ! -f "$2/$MARKER" ] && [ -n "$(entry "$1/base" 'VSWAP.*')" ]; then
        mv -f "$1/$BACKUP" "$1/$OLDBACKUP"
    fi
}

# Are there saves of the DOS version? folder, extension
has_saves () { [ -n "$(entry "$1" "SAVEGAM?.$2")" ]; }

copy_saves () { find "$1/" -maxdepth 1 -iname "SAVEGAM?.$2" -exec cp -f {} "$3/" \; 2>/dev/null; }

# The program imports them when it starts, it needs this file for it.
# folder of the program, folder with the saves, extension, folder with the game if it is a copy
import_saves () {
    [ -n "$import" ] && [ ! -e "$1/saves/imported.txt" ] && has_saves "$2" "$3" || return 0
    [ -z "$4" ] || copy_saves "$2" "$3" "$4"
    : > "$1/importsaves"
}

# folder of the program, the disc
copy_music () {
    [ -n "$music" ] && [ -n "$2" ] || return 0
    # The helper switches it on in the settings next to itself
    rm -f "${work:?}/wolf3d.ini"
    [ ! -f "$1/wolf3d.ini" ] || cp "$1/wolf3d.ini" "$work/"
    if SteamDeck=1 helper --copymusic "$2" "$1/Music" && cp -f "$work/wolf3d.ini" "$1/"; then
        MusicText="The Macintosh version will now play the 3DO music."
    else
        MusicText="The 3DO music couldn't be copied. The Macintosh version will use its original music instead."
    fi
}

copy_error () { problem "The game files couldn't be copied. $1 was not installed."; }

# The normal version in Steam: W or S
install_steam () {
    local dir=${Steam[$1]} prog=${ProgDir[$1]} name="${Title[$1]} Classic Redux" old
    not_running || return 1
    check_backup "$dir" "$prog"
    old=$(placed_name "$prog")
    if [ -f "$dir/$BACKUP" ] || [ -n "$old" ]; then
        # Back to the normal version
        remove_placed "$prog"
        restore_steam "$dir" "$old" || return 1
    fi
    rm -f "${prog:?}/importsaves"
    put_program "$prog" "${Program[$1]}" "${Original[$1]}" || { config_error "$name"; return 1; }
    import_saves "$prog" "$(entry "$dir" base)" "${Kind[$1]}" ""
}

# One of the found games takes the place of the one in Steam: W or S, name, kind, source, disc, 1 if it has saves of the DOS version
install_place () {
    local dir=${Steam[$1]} prog=${ProgDir[$1]} name=$2 old
    rm -rf "${dir:?}/${NEWGAME:?}"
    if ! helper --copygame "$3" "$4" "$dir/$NEWGAME"; then
        rm -rf "${dir:?}/${NEWGAME:?}"
        copy_error "$name"
        return 1
    fi
    # The folder with the saves can be packed in a moment
    rm -rf "${work:?}/saves"
    mkdir "$work/saves"
    [ "$6" != 1 ] || copy_saves "$4" "$3" "$work/saves"
    not_running || { rm -rf "${dir:?}/${NEWGAME:?}"; return 1; }
    check_backup "$dir" "$prog"
    rm -f "${prog:?}/importsaves"
    if [ ! -f "$dir/$BACKUP" ] && ! helper --backup "$dir" "${prog##*/}" "$dir/$BACKUP"; then
        rm -rf "${dir:?}/${NEWGAME:?}"
        problem "A backup of the Steam version couldn't be created. Nothing was changed, and $name was not installed."
        return 1
    fi
    rm -f "${prog:?}/${Original[$1]:?}"             # it is in the backup
    old=$(placed_name "$prog")
    if [ "$old" != "$name" ]; then
        remove_placed "$prog"
        # Its saved games from the last time
        [ ! -d "$prog/saves of $name" ] || mv "$prog/saves of $name" "$prog/saves"
    fi
    if printf '[game]\r\nname=%s\r\n' "$name" > "$prog/$MARKER" && put_program "$prog" "${Program[$1]}" "" \
        && rm -rf "${prog:?}/game" && mv "$dir/$NEWGAME" "$prog/game"; then
        import_saves "$prog" "$work/saves" "$3" "$prog/game"
        case $name in
            "Wolfenstein 3D Macintosh"*) copy_music "$prog" "$5" ;;
        esac
        return 0
    fi
    # Everything as it was in Steam
    rm -rf "${dir:?}/${NEWGAME:?}"
    remove_placed "$prog"
    restore_program "$prog" "${Program[$1]}" "${Original[$1]}"
    rm -f "${prog:?}/wolf3dport-license.txt"
    restore_steam "$dir" "$name"
    config_error "$name"
    return 1
}

icon_for () {
    case $1 in
        "Rise of the Triad"*) echo triad ;;
        "Spear of Destiny Beta"*) echo proto ;;
        "Spear"*) echo spear ;;
        "Wolfenstein 3D Macintosh"*) echo mac ;;
        "Wolfenstein 3D Prototype"*) echo proto ;;
        "Wolfenstein 3D SNES"*) echo snes ;;
        "Wolfenstein 3D PC-9"*) echo pc98 ;;
        *) echo wolf3dport ;;
    esac
}

# A game in a folder of its own: name, kind, source, disc, 1 if it has saves of the DOS version
install_own () {
    local name=$1 source=$3 target=$dest/$1 old
    not_running || return 1
    # It is installed in another folder and the player wants it here now
    old=$(own_folder "$name")
    if [ -n "$old" ] && [ "$old" != "$target" ]; then
        if [ -e "$target" ] || ! mkdir -p "$dest" || ! mv "$old" "$target"; then
            problem "$name couldn't be moved to the new folder. It has been left where it was and hasn't been changed."
            return 1
        fi
        remember "$target"; forget "$old"
        Moved+=("$old")
        [ "${old%/*}" = "$HOME" ] || tidy "${old%/*}"
        # The files can come from the folder that was just moved
        [ "${source#"$old/"}" = "$source" ] || source=$target/${source#"$old/"}
    fi
    mkdir -p "$target"
    rm -rf "${target:?}/${NEWGAME:?}"
    if ! helper --copygame "$2" "$source" "$target/$NEWGAME"; then
        rm -rf "${target:?}/${NEWGAME:?}"
        tidy "$target" "$dest"
        copy_error "$name"
        return 1
    fi
    if ! put_program "$target" wolf3dport.exe "" || ! rm -rf "${target:?}/game" || ! mv "$target/$NEWGAME" "$target/game"; then
        rm -rf "${target:?}/${NEWGAME:?}"
        copy_error "$name"
        return 1
    fi
    helper --icon "$work/$(icon_for "$name").ico" "$target/wolf3dport.png"
    remember "$target"
    [ "$5" != 1 ] || import_saves "$target" "$source" "$2" "$target/game"
    case $name in
        "Wolfenstein 3D Macintosh"*) copy_music "$target" "$4" ;;
    esac
    return 0
}

# ---------------------------------------------------------------------------
# The Steam library. Steam would write over our changes, so it must not run.

steam_runs () { pgrep -x steam >/dev/null; }

close_steam () {
    local i
    steam_runs || return 0
    command -v steam >/dev/null || return 1
    busy "Closing Steam..."
    SteamWasOn=1
    (steam -shutdown >/dev/null 2>&1 &)
    for ((i = 0; i < 60; i++)); do
        steam_runs || { sleep 1; return 0; }
        sleep 1
    done
    return 1
}

start_steam () {
    [ -n "$SteamWasOn" ] || return 0
    SteamWasOn=""
    (setsid steam -silent >/dev/null 2>&1 < /dev/null &)
}

# The version of Proton that is there already, otherwise Steam downloads one
proton () {
    local library name best=""
    while IFS= read -r library; do
        [ ! -d "$library/common/Proton - Experimental" ] || { echo proton_experimental; return; }
        for name in "$library/common/Proton "[0-9]*; do
            name=$(sed -n 's/^Proton \([0-9]*\)\.0.*/\1/p' <<< "${name##*/}")
            [ -n "$name" ] && [ "$name" -ge 7 ] && [ "$name" -gt "${best:-0}" ] && best=$name
        done
    done < <(libraries)
    echo "proton_${best:-experimental}"
}

# Folders of the games to add. Prints the numbers.
add_to_steam () {
    local root dir id tool code=0
    root=$(steam_roots | head -n 1); tool=$(proton)
    for dir in "$@"; do
        id=$("$work/wolf3dport-helper" --addgame "$root" "${dir##*/}" "$dir" wolf3dport.exe "$dir/wolf3dport.png" "$tool" 2>/dev/null) || code=1
        id=$(tail -n 1 <<< "$id")
        [[ $id =~ ^[0-9]+$ ]] && echo "$id"
    done
    return $code
}

remove_from_steam () {
    local root dir
    while IFS= read -r root; do
        for dir in "$@"; do
            helper --removegame "$root" "$dir" wolf3dport.exe
        done
    done < <(steam_roots)
}

in_steam () {
    local root
    while IFS= read -r root; do
        grep -aqsF "\"$1/wolf3dport.exe\"" "$root"/userdata/*/config/shortcuts.vdf && return 0
    done < <(steam_roots)
    return 1
}

# ---------------------------------------------------------------------------
# Uninstall

delete_saves () {
    [ -d "$1" ] || return 0
    rm -f "${1:?}"/savegam?.* "${1:?}/savegam.tmp" "${1:?}"/config.* "${1:?}/imported.txt"
    tidy "$1"
}

# All saved games and settings in the folder of a program
delete_all_saves () {
    local dir
    rm -f "${1:?}/wolf3d.ini" "${1:?}"/WSHOT???.BMP
    delete_saves "$1/saves"
    # Other versions that were in the place in Steam before
    for dir in "$1/saves of "*; do delete_saves "$dir"; done
}

# W or S
uninstall_steam () {
    local dir=${Steam[$1]} prog=${ProgDir[$1]} program=${Program[$1]} original=${Original[$1]} old gone="" file bad=""
    [ -n "$(entry "$prog" "$program")" ] || gone=1
    old=$(placed_name "$prog")
    [ -z "$delete" ] || delete_all_saves "$prog"
    if [ -n "$gone" ]; then
        rm -f "${prog:?}/${original:?}"             # the game was removed in Steam
    else
        restore_program "$prog" "$program" "$original"
    fi
    rm -f "${prog:?}/importsaves" "${prog:?}/wolf3dport-license.txt" "${prog:?}"/*.exe.new
    remove_placed "$prog"
    if [ -n "$gone" ]; then
        # Nobody needs the files any more, but saved games can be in the backup
        [ -z "$delete" ] || rm -f "${dir:?}/${BACKUP:?}" "${dir:?}/${OLDBACKUP:?}"
        tidy "$prog" "$dir/base" "$dir"
        return 0
    fi
    restore_steam "$dir" "$old" || bad=1
    if [ -n "$delete" ]; then
        rm -f "${dir:?}/${OLDBACKUP:?}"
        delete_all_saves "$prog"                    # the ones of the normal version were in the backup
    fi
    # The program can still be ours if it was replaced by hand, without a copy of the original
    file=$(entry "$prog" "$program")
    if [ -z "$file" ] || is_port "$file"; then
        [ -z "$file" ] || rm -f "${file:?}"
        [ -n "$bad" ] || Verify=1
    fi
    return 0
}

uninstall_own () {
    local dir=${1:?}
    rm -f "${dir:?}/wolf3dport.exe" "${dir:?}/wolf3dport-license.txt" "${dir:?}/wolf3dport.png" "${dir:?}/importsaves" \
        "${dir:?}/Music"/Song* "${dir:?}"/*.exe.new
    rm -rf "${dir:?}/game" "${dir:?}/${NEWGAME:?}"
    [ -z "$delete" ] || delete_all_saves "$dir"
    # Stays if there are still saves in it. The folder for the games goes only if nothing else is in it.
    tidy "$dir/Music" "$dir/saves" "$dir"
    [ "${dir%/*}" = "$HOME" ] || tidy "${dir%/*}"
    forget "$dir"
}

# Numbers of the installed games
uninstall () {
    local i folders=() library="" manual=""
    not_running || return 1
    unpack
    for i in "$@"; do
        [ -z "${InstWhich[i]}" ] || continue
        folders+=("${InstDir[i]}")
        ! in_steam "${InstDir[i]}" || library=1
    done
    if [ -n "$library" ]; then
        [ -n "$silent" ] || ! steam_runs || message "Steam will now be closed for a moment to remove the games from your library."
        if close_steam; then
            remove_from_steam "${folders[@]}"
            for i in "${folders[@]}"; do ! in_steam "$i" || manual=1; done
        else
            manual=1
        fi
        start_steam
    fi
    for i in "$@"; do
        if [ -n "${InstWhich[i]}" ]; then
            uninstall_steam "${InstWhich[i]}"
        else
            uninstall_own "${InstDir[i]}"
        fi
    done
    [ -z "$Verify" ] || message "The Steam version's original files had been manually modified before installation, so they couldn't be restored. To get them back, $VERIFY"
    [ -z "$manual" ] || message "The games couldn't be removed from your Steam library. To remove one yourself, right-click it in Steam, select Manage, and then Remove non-Steam game from your library."
    return 0
}

# ---------------------------------------------------------------------------

work="" MusicText="" Moved=() SteamWasOn="" Verify=""
find_steam
find_installed

# The new version for everything that is installed already
update () {
    local i which original
    not_running || return 1
    unpack
    Updated=""
    for i in "${!InstName[@]}"; do
        ! older "$VERSION" "${InstVersion[i]:-0}" || continue       # newer than this setup
        which=${InstWhich[i]}
        if [ -n "$which" ]; then
            original=${Original[$which]}
            [ ! -f "${Steam[$which]}/$BACKUP" ] || original=""      # it is in there
            put_program "${InstDir[i]}" "${Program[$which]}" "$original" || { config_error "${InstName[i]}"; continue; }
        else
            put_program "${InstDir[i]}" wolf3dport.exe "" || { copy_error "${InstName[i]}"; continue; }
        fi
        Updated="$Updated${InstName[i]}"$'\n'
    done
    [ -n "$Updated" ]
}

if [ -n "$silent" ]; then
    code=0
    if [ "$mode" = install ]; then
        [ -n "${Mode[W]}${InstName[*]}" ] || [ "${Mode[S]}" = steam ] || fail "No Steam version was found on this Steam Deck."
        unpack
        for which in W S; do
            if [ "${Mode[$which]}" = steam ] && [ ! -f "${ProgDir[$which]}/$MARKER" ]; then install_steam $which || code=1; fi
        done
        find_installed
        update || code=1
        printf 'Now you have version %s of:\n%s\n' "$VERSION" "$Updated"
    else
        numbers=()
        for i in "${!InstName[@]}"; do
            if [ "$mode" = uninstall ] || [ -n "${InstWhich[i]}" ]; then numbers+=("$i"); fi
        done
        if [ ${#numbers[@]} -gt 0 ]; then uninstall "${numbers[@]}" || code=1; fi
        [ $code = 1 ] || echo "The original version has been restored."
    fi
    exit $code
fi

# --- What to do -------------------------------------------------------------

mode=install
text="" old="" same=""
for i in "${!InstName[@]}"; do
    text="$text${InstName[i]}${InstVersion[i]:+, version ${InstVersion[i]}}"$'\n'
    if [ "${InstVersion[i]}" = "$VERSION" ]; then same=1
    elif older "${InstVersion[i]:-0}" "$VERSION"; then old=1; fi
done
if [ ${#InstName[@]} -gt 0 ]; then
    lines=()
    if [ -n "$old" ]; then lines+=(update "Update to version $VERSION")
    elif [ -n "$same" ]; then lines+=(update "Reinstall version $VERSION")
    fi
    mode=$(menu "$NAME is already installed on this Steam Deck.

$text
Your saved games and settings will be kept." "${lines[@]}" install "Add another game or choose your games again" uninstall "Uninstall")
else
    first="Dusting off your old Wolfenstein 3D floppies? Or firing it up from Steam? Tracked down"
    last="Your original files are kept safe, and you can undo everything at any time.

Please close any running games before continuing."
    if [ -z "${Mode[W]}${Mode[S]}" ]; then
        first="Dusting off your old Wolfenstein 3D floppies? Tracked down"
        last="No Steam version was found on this Steam Deck, so just select the folder containing your game files in the next step."
    fi
    ask "Get psyched!

$first a Spear of Destiny beta? Or found a boxed Macintosh copy at Goodwill?

Bring your own copy, and this gets it running on your Steam Deck: DOS, Macintosh, Super Nintendo, Japanese PC-98, prototypes, and even an early version of Rise of the Triad.

It plays just like you remember, now with full controller support, touchpads, widescreen, quick saves, and more. Every extra is optional.

The games are not included. $last" Next Cancel || exit 0
fi

case $mode in
    update)
        update || exit 1
        it=it
        [ "$(grep -c . <<< "$Updated")" = 1 ] || it=them
        message "All done!

Now you have version $VERSION of:
$Updated
You can launch $it the same way as before.

To undo these changes, run this setup again and choose Uninstall."
        exit 0 ;;
    uninstall)
        numbers=(0)
        if [ ${#InstName[@]} -gt 1 ]; then
            lines=()
            for i in "${!InstName[@]}"; do lines+=("$i" "${InstName[i]}" off); done
            chosen=$(choose "What would you like to uninstall?

Select every game you want to remove." "${lines[@]}") || exit 0
            mapfile -t numbers <<< "$chosen"
        else
            ask "${InstName[0]} will be removed from the folder below. Click Uninstall to continue.

${InstDir[0]}" Uninstall Cancel || exit 0
        fi
        names=""
        for i in "${numbers[@]}"; do names="$names${InstName[i]}"$'\n'; done
        case $(ask_two "Do you also want to delete all saved games and settings of:

$names" Keep Delete) in
            1) ;;
            2) delete=1 ;;
            *) exit 0 ;;
        esac
        uninstall "${numbers[@]}" || exit 1
        text="All done!

Uninstalled:
$names"
        [ -n "$delete" ] || text="$text
Your saved games and settings were kept."
        message "$text"
        exit 0 ;;
    install) ;;
    *) exit 0 ;;
esac

# --- Which games? -----------------------------------------------------------

unpack
Count=0 disc="" want=1
if [ -n "${Mode[W]}${Mode[S]}" ]; then
    lines=()
    for which in W S; do
        [ -n "${Mode[$which]}" ] || continue
        if [ "${Mode[$which]}" = own ]; then
            lines+=("$which" "${Title[$which]} (available outside Steam)" on)
        elif [ -f "${ProgDir[$which]}/$MARKER" ]; then
            lines+=("$which" "${Title[$which]} (restore the DOS version in Steam)" off)
        else
            lines+=("$which" "${Title[$which]} (launch it with Play in Steam)" on)
        fi
    done
    chosen=$(choose "Which games?

These games were found on your Steam Deck." "${lines[@]}" F "Another version of the game (choose a folder)" off) || exit 0
    for which in W S; do
        ! grep -qx $which <<< "$chosen" || Wanted[$which]=1
    done
    grep -qx F <<< "$chosen" || want=""
fi

# --- Where is your game? ----------------------------------------------------

GTitle=() GLabel=() GKind=() GSource=() GSaves=() GDo=()
if [ -n "$want" ]; then
    message "Where is your game?

In the next window, choose the folder containing your game. This setup will look for the game in that folder and all its subfolders.

It doesn't matter which version you have. Nothing in that folder is changed; the game files are copied."
    start=$HOME/Downloads
    [ -d "$start" ] || start=$HOME
    while :; do
        start=$(folder "Choose the folder containing your game" "$start")
        [ -n "$start" ] && [ -d "$start" ] || exit 0
        busy "Looking for games..."
        : > "$work/games.ini"
        helper --findgames "$start" "$work/games.ini"
        Count=$(ini "$work/games.ini" list count); Count=${Count:-0}
        disc=$(ini "$work/games.ini" list disc)
        if [ "$Count" = 0 ]; then
            if [ "$(ini "$work/games.ini" list damaged)" = 1 ]; then
                message "A game was found in this folder, but some of its files are damaged or incomplete, so it can't be used.

Please copy the game files again from the original, or choose another folder."
            elif [ "$(ini "$work/games.ini" list unknown)" = 1 ]; then
                message "A game was found in this folder, but it has been modified or is an unknown version that this setup doesn't recognize, so it can't be used.

Please choose a folder containing an original copy of the game."
            else
                message "No game was found in this folder.

Please choose the folder containing your game. If your game is in a ZIP file, extract its contents first."
            fi
            continue
        fi
        GTitle=() GLabel=() GKind=() GSource=() GSaves=() GDo=()
        for ((i = 0; i < Count; i++)); do
            GTitle+=("$(ini "$work/games.ini" "$i" title)"); GLabel+=("$(ini "$work/games.ini" "$i" label)")
            GKind+=("$(ini "$work/games.ini" "$i" kind)"); GSource+=("$(ini "$work/games.ini" "$i" source)")
            GSaves+=("$(ini "$work/games.ini" "$i" saves)"); GDo+=("")
        done
        if [ "$Count" = 1 ]; then
            case $(ask_two "This was found:

${GLabel[0]}

If this is the right game, continue. Otherwise, go back and choose another folder." Next Back) in
                1) GDo[0]=1; break ;;
                2) continue ;;
                *) exit 0 ;;
            esac
        fi
        lines=()
        for ((i = 0; i < Count; i++)); do lines+=("$i" "${GLabel[i]}" off); done
        chosen=$(choose "This was found.

Select the games you want to install:" "${lines[@]}") || exit 0
        while IFS= read -r i; do GDo[i]=1; done <<< "$chosen"
        break
    done
fi

# --- The Play button in Steam -----------------------------------------------

for which in W S; do
    [ "${Mode[$which]}" = steam ] || continue
    lines=()
    for ((i = 0; i < Count; i++)); do
        # Everything except Rise of the Triad
        [ -z "${GDo[i]}" ] || [ "${GTitle[i]#Rise of the Triad}" != "${GTitle[i]}" ] || lines+=("$i" "${GLabel[i]}")
    done
    [ ${#lines[@]} -gt 0 ] || continue
    chosen=$(menu "The Play button in Steam

If you choose a game here, it replaces the Steam version. Before that happens, the Steam version's files are packed into a single backup file. They're restored when you uninstall the game.

Only one version of a game can be in its Steam folder at a time. If you choose a different version later, it replaces the one currently there. Your saved games are kept.

If you're not sure, leave it as it is.

Clicking Play for ${Title[$which]} in Steam will launch:" keep "Leave it as it is" "${lines[@]}")
    [ -n "$chosen" ] || exit 0
    # The normal version stays out of the way then
    [ "$chosen" = keep ] || { Pick[$which]=$chosen; Wanted[$which]=""; }
done

# The first mission from the folder of Wolfenstein 3D would have the same place as the one that the player has chosen
if [ "${Mode[S]}" = own ]; then
    for ((i = 0; i < Count; i++)); do
        [ "${GDo[i]}${GTitle[i]}" != "1Spear of Destiny" ] || [ "${Pick[W]}" = "$i" ] || Wanted[S]=""
    done
fi

# --- Music and saved games --------------------------------------------------

mac="" saves=""
for ((i = 0; i < Count; i++)); do
    [ -n "${GDo[i]}" ] || continue
    [ "${GTitle[i]#Wolfenstein 3D Macintosh}" = "${GTitle[i]}" ] || mac=1
    [ "${GSaves[i]}" != 1 ] || saves=1
done
if [ -n "$mac" ] && [ -n "$disc" ]; then
    ask "A 3DO version disc was also found.

The 3DO version features new recordings of the same songs, which the Macintosh version can play.

Only the music is copied. You can switch between the original and 3DO music in the game: Settings > Volume > 3DO Music." \
        "Use the music of the 3DO version" "Don't use it" || music=""
fi

for which in W S; do
    [ -z "${Wanted[$which]}" ] || ! has_saves "${Source[$which]}" "${Kind[$which]}" || saves=1
done
[ -z "$saves" ] || ask "Saved games from the old DOS version were found. You can copy them to the new version and pick up where you left off.

The original save files won't be changed, and existing saves in the new version won't be overwritten." \
    "Import my old saved games" "Don't import" || import=""

# --- Where should it be installed? ------------------------------------------

own=""
[ "${Wanted[S]}${Mode[S]}" != 1own ] || own=1
for ((i = 0; i < Count; i++)); do
    [ -z "${GDo[i]}" ] || [ "${Pick[W]}" = "$i" ] || [ "${Pick[S]}" = "$i" ] || own=1
done
dest=$HOME/Games addto=""
if [ -n "$own" ]; then
    # Next to the ones that are there already
    for i in "${!InstName[@]}"; do
        [ -n "${InstWhich[i]}" ] || { dest=${InstDir[i]%/*}; break; }
    done
    while :; do
        case $(ask_two "Where should it be installed?

Each game gets its own folder inside the folder shown below. If you're not sure, just click Install.

$dest

If the game is already installed in another folder, it will be moved along with its saved games and settings." Install "Choose another folder") in
            1)
                new=""
                [ -d "$dest" ] || new=1
                if mkdir -p "$dest/classic-redux-test" 2>/dev/null; then
                    tidy "$dest/classic-redux-test"
                    [ -z "$new" ] || tidy "$dest"
                    break
                fi
                message "Files can't be written to this folder. Please choose another one." ;;
            2)
                new=$dest
                [ -d "$new" ] || new=$HOME
                new=$(folder "Install to" "$new")
                [ -z "$new" ] || dest=${new%/} ;;
            *) exit 0 ;;
        esac
    done
    ! ask "Do you want to add your games to your Steam library? They need to be there so you can launch them in Gaming Mode.

Steam will be closed for a moment while they're added." "Add to Steam" "Don't add" || addto=1
fi

# --- Install ----------------------------------------------------------------

busy "Installing..."
steamdone="" ownnames="" owndirs=() play="" number=0

if [ -n "${Wanted[W]}" ] && install_steam W; then
    steamdone=1 play=${AppId[W]} number=$((number + 1))
fi
if [ -n "${Wanted[S]}" ]; then
    if [ "${Mode[S]}" = steam ]; then
        if install_steam S; then steamdone=1 play=${play:-${AppId[S]}} number=$((number + 1)); fi
    elif install_own "$SPEARNAME" sod "${Source[S]}" "" 1; then
        ownnames="$ownnames$SPEARNAME"$'\n'; owndirs+=("$dest/$SPEARNAME")
    fi
fi
for ((i = 0; i < Count; i++)); do
    [ -n "${GDo[i]}" ] && [ "${Pick[W]}" != "$i" ] && [ "${Pick[S]}" != "$i" ] || continue
    name="${GTitle[i]} Classic Redux"
    # The one in Steam has this name, but a game that is there already keeps it
    if [ -z "$(own_folder "$name")" ]; then
        if [ "${Mode[W]}$name" = "steam$NAME" ] || [ "${Mode[S]}$name" = "steam$SPEARNAME" ]; then
            name="${GTitle[i]} Without Steam Classic Redux"
        fi
    fi
    if install_own "$name" "${GKind[i]}" "${GSource[i]}" "$disc" "${GSaves[i]}"; then
        ownnames="$ownnames$name"$'\n'; owndirs+=("$dest/$name")
    fi
done
# Last, because the other games can come from a folder that is packed now
for which in W S; do
    i=${Pick[$which]}
    [ -n "$i" ] || continue
    other=W
    [ $which = S ] || other=S
    # The same version can be in both places. It keeps the number, the saved games are in a folder with this name.
    name="${GTitle[i]} in Steam Classic Redux"
    second="${GTitle[i]} in Steam 2 Classic Redux"
    if [ "$(placed_name "${ProgDir[$which]}")" = "$second" ] || [ "$(placed_name "${ProgDir[$other]:-/nowhere}")" = "$name" ]; then
        name=$second
    fi
    if install_place $which "$name" "${GKind[i]}" "${GSource[i]}" "$disc" "${GSaves[i]}"; then
        steamdone=1 play=${play:-${AppId[$which]}} number=$((number + 1))
    fi
done
[ -n "$steamdone$ownnames" ] || exit 1

# --- The Steam library ------------------------------------------------------

library=$addto manual=""
for dir in "${Moved[@]}"; do
    # The entry has the old folder
    ! in_steam "$dir" || library=1
done
if [ ${#owndirs[@]} -gt 0 ] && [ -n "$library" ]; then
    manual=1
    if close_steam; then
        [ ${#Moved[@]} = 0 ] || remove_from_steam "${Moved[@]}"
        if ids=$(add_to_steam "${owndirs[@]}"); then
            manual=""
            play=${play:-$(printf %u $(($(head -n 1 <<< "$ids") << 32 | 0x02000000)))}
        fi
    fi
    start_steam
    [ -z "$manual" ] || message "Not everything could be added to your Steam library. You can do it yourself:

In Steam, open the Games menu, select Add a Non-Steam Game to My Library, and choose wolf3dport.exe in your game's folder. Then open the game's Properties, go to Compatibility, and select Proton Experimental.

Your games are in this folder:
$dest"
fi

# --- All done! --------------------------------------------------------------

text="All done!
"
[ -z "$MusicText" ] || text="$text
$MusicText
"
if [ -n "$steamdone" ]; then
    text="$text
Return to Gaming Mode. From now on, just click Play in Steam. If the original version is ever restored, run this setup again.
"
fi
if [ -n "$ownnames" ]; then
    count=$(grep -c . <<< "$ownnames")
    number=$((number + count))
    if [ "$count" -gt 3 ]; then
        text="$text
$count games were installed on your Steam Deck.
"
    else
        text="$text
Installed on your Steam Deck:
$ownnames"
    fi
    if [ -n "$library" ] && [ -z "$manual" ]; then
        text="$text
In Gaming Mode, you can find them in your library under Non-Steam.
"
    fi
fi
text="$text
If the controller buttons don't work, open the game's controller settings in Steam and select the Gamepad With Joystick Trackpad layout.

To undo these changes, run this setup again and choose Uninstall."

# With several games nobody knows which one would start
if [ $number = 1 ] && [ -n "$play" ] && command -v steam >/dev/null; then
    ! ask "$text" "Play now" Close || (setsid steam "steam://rungameid/$play" >/dev/null 2>&1 < /dev/null &)
else
    message "$text"
fi
exit 0
__PROGRAM__
