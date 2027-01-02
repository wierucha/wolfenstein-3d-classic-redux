; Installer for Wolfenstein 3D Classic Redux. Finds Wolfenstein 3D and Spear of Destiny in the Steam
; libraries by itself. For every other version the player chooses a folder or a disc. The program looks for
; games there and copies the files that are needed (--findgames, --copygame and --copymusic, see finder.cpp). Each game has
; its own folder, its own icon and its own entry in the Windows settings.
; Build: makensis -DVERSION=1.3.0 -DEXE=path\wolf3dport.exe -DOUT=Wolfenstein-3D-Classic-Redux-Setup.exe installer.nsi

Unicode true
Target amd64-unicode
SetCompressor /SOLID lzma

!include MUI2.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!include WordFunc.nsh
!include nsDialogs.nsh
!insertmacro un.GetParameters
!insertmacro un.GetOptions

!define NAME "Wolfenstein 3D Classic Redux"
!define SPEARNAME "Spear of Destiny Classic Redux"
!define APPID 2270
!define SPEARAPPID 9000
!define UNINSTKEYS "Software\Microsoft\Windows\CurrentVersion\Uninstall"

Name "${NAME} ${VERSION}"
OutFile "${OUT}"
RequestExecutionLevel user
InstallDir ""
AllowRootDirInstall true
ShowInstDetails nevershow
ShowUninstDetails nevershow
SpaceTexts none
BrandingText "${NAME} by wierucha"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=0 ProductName "${NAME}"
VIAddVersionKey /LANG=0 ProductVersion "${VERSION}"
VIAddVersionKey /LANG=0 FileVersion "${VERSION}"
VIAddVersionKey /LANG=0 FileDescription "${NAME} Setup"
VIAddVersionKey /LANG=0 LegalCopyright "Copyright (C) 2026 wierucha. Based on Intenseflow, Wolf4SDL and the source by id Software. GPL-2.0"
VIAddVersionKey /LANG=0 CompanyName "wierucha"

; The two games in Steam, W = Wolfenstein 3D, S = Spear of Destiny. The mode is steam, or own for the first
; mission of Spear of Destiny that comes with Wolfenstein 3D. It is empty if there is none.
Var WMode
Var WSource        ; folder with the data files
Var WSteam         ; folder of the Steam version
Var WDo            ; 1 = install it
Var SMode
Var SSource
Var SSteam
Var SDo

; The game that is installed right now
Var Mode
Var Source
Var Kind           ; of the files, for --copygame
Var Target         ; becomes $INSTDIR
Var ProgDir        ; folder of the program
Var Program        ; and its name
Var GameName
Var UninstKey
Var Icon

Var Choice         ; the folder the player chose
Var Count          ; number of games in it
Var List           ; the window with these games
Var Folder         ; 1 = ask for a folder
Var WBox
Var SBox
Var FolderBox
Var WelcomeText
Var DoneText
Var ImportBox
Var Import         ; 1 = import the old saves
Var ImportText     ; what became of them
Var Disc           ; image of the 3DO version in the chosen folder
Var MusicBox
Var WithMusic      ; 1 = copy its music for the Macintosh version
Var MusicText      ; what became of it
Var Gone           ; 1 = the game was removed in Steam
Var NewDest        ; 1 = the folder for them was not there before
Var DestDir        ; folder for the games that are not in Steam, each one has its own folder in it
Var Updating       ; 1 = only bring what is installed up to date
Var InstCount      ; number of installed games that are not newer than this setup, see installed.ini
Var InstOld        ; 1 = one of them is older
Var UpdateBox
Var OtherBox
Var GamesDone      ; number of games that were installed or updated
Var SteamStart     ; number of the first installed game in Steam
Var FirstOwn       ; folder of the first game that is not in Steam
Var Imported
Var NotImported
Var NewIcons       ; number of desktop icons
Var ThisGame       ; number in the list
Var LastGame
Var WPick          ; number in games.ini of the version that takes the place of Wolfenstein 3D in Steam, empty = none
Var SPick          ; the same for Spear of Destiny
Var WList
Var SList
Var LinkDesk       ; 1 = make the shortcuts on the desktop
Var LinkStart      ; 1 = and in the Start menu
Var StartBox
Var LinkCount      ; number of games in shortcuts.ini, these can get a shortcut on the desktop
Var OldName        ; of what was in the place in Steam before

!define NEWGAME "wolf3dport-new"      ; folder for the copied files until everything else worked
!define BACKUP "Steam version backup.zip"
!define OLDBACKUP "Old Steam version backup.zip"
; Only if a game without Steam has the usual name already
!define STEAMNAME "Wolfenstein 3D Steam Version Classic Redux"
!define STEAMSPEAR "Spear of Destiny Steam Version Classic Redux"

!define MUI_ICON "..\dist\wolf3dport.ico"
!define MUI_UNICON "..\dist\wolf3dport.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "$(WelcomeTitle)"
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW WelcomeShow
!insertmacro MUI_PAGE_WELCOME

; Only shown if the port is installed already
Page custom UpdateShow UpdateLeave

; Only shown if something was found
Page custom GamesShow GamesLeave

; Only shown if nothing was found or the player wants it
!define MUI_PAGE_CUSTOMFUNCTION_PRE FolderPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE FolderLeave
!define MUI_PAGE_HEADER_TEXT "$(FolderTitle)"
!define MUI_PAGE_HEADER_SUBTEXT "$(FolderSubtitle)"
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(FolderText)"
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Folder with the game"
!insertmacro MUI_PAGE_DIRECTORY

; What was found there
Page custom FoundShow FoundLeave

; Only shown if a game was chosen that can take the place of one in Steam
Page custom PlaceShow PlaceLeave

; Only shown if there is a disc of the 3DO version next to the Macintosh version
Page custom MusicShow MusicLeave

; Only shown if there are saved games of the DOS version
Page custom ImportShow ImportLeave

; Only shown for games that are not in Steam
!define MUI_PAGE_CUSTOMFUNCTION_PRE DestPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DestLeave
!define MUI_PAGE_HEADER_TEXT "$(DestTitle)"
!define MUI_PAGE_HEADER_SUBTEXT "$(DestSubtitle)"
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(DestText)"
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Install to"
!define MUI_DIRECTORYPAGE_VARIABLE $DestDir
!insertmacro MUI_PAGE_DIRECTORY

!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TEXT_LARGE
!define MUI_FINISHPAGE_TITLE "$(DoneTitle)"
!define MUI_FINISHPAGE_TEXT "$ImportText$MusicText$DoneText"
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "$(PlayNow)"
!define MUI_FINISHPAGE_RUN_FUNCTION StartGame
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_TEXT "$(DoneDesktop)"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION DesktopShortcuts
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!define MUI_PAGE_CUSTOMFUNCTION_SHOW DoneShow
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE DoneLeave
!insertmacro MUI_PAGE_FINISH

; Only shown if several games are installed, otherwise the simple question comes
UninstPage custom un.ListShow un.ListLeave
!define MUI_PAGE_CUSTOMFUNCTION_PRE un.ConfirmPre
!define MUI_PAGE_CUSTOMFUNCTION_SHOW un.ConfirmShow
!define MUI_UNCONFIRMPAGE_TEXT_TOP "$(ConfirmText)"
!define MUI_UNCONFIRMPAGE_TEXT_LOCATION "$(ConfirmFolder)"
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

LangString WelcomeTitle ${LANG_ENGLISH} "Get psyched!"
LangString WelcomeSteam ${LANG_ENGLISH} "Dusting off your old Wolfenstein 3D floppies? Or firing it up from Steam? Tracked down a Spear of Destiny beta? Or found a boxed Macintosh copy at Goodwill?$\r$\n$\r$\nBring your own copy, and this gets it running on your PC: DOS, Macintosh, Super Nintendo, Japanese PC-98, prototypes, and even an early version of Rise of the Triad.$\r$\n$\r$\nIt plays just like you remember, now with Xbox and PlayStation controllers, widescreen, quick saves, and more. Every extra is optional.$\r$\n$\r$\nThe games are not included. Your original files are kept safe, and you can undo everything at any time.$\r$\n$\r$\nPlease close any running games before continuing."
LangString WelcomeOwn ${LANG_ENGLISH} "Dusting off your old Wolfenstein 3D floppies? Tracked down a Spear of Destiny beta? Or found a boxed Macintosh copy at Goodwill?$\r$\n$\r$\nBring your own copy, and this gets it running on your PC: DOS, Macintosh, Super Nintendo, Japanese PC-98, prototypes, and even an early version of Rise of the Triad.$\r$\n$\r$\nIt plays just like you remember, now with Xbox and PlayStation controllers, widescreen, quick saves, and more. Every extra is optional.$\r$\n$\r$\nThe games are not included. No Steam version was found on this computer, so just select the folder containing your game files or insert your original disc in the next step."
LangString UpdateTitle ${LANG_ENGLISH} "Already installed"
LangString UpdateSubtitle ${LANG_ENGLISH} "${NAME} is already installed on this computer."
LangString UpdateOld ${LANG_ENGLISH} "Update to version ${VERSION}"
LangString UpdateSame ${LANG_ENGLISH} "Reinstall version ${VERSION}"
LangString UpdateInfo ${LANG_ENGLISH} "Your saved games and settings will be kept."
LangString UpdateOther ${LANG_ENGLISH} "Add another game or choose your games again"
LangString DoneUpdate ${LANG_ENGLISH} "Now you have version ${VERSION} of:"
LangString DoneAsBefore ${LANG_ENGLISH} "You can launch it the same way as before."
LangString DoneAsBeforeMany ${LANG_ENGLISH} "You can launch them the same way as before."
LangString DestTitle ${LANG_ENGLISH} "Where should it be installed?"
LangString DestSubtitle ${LANG_ENGLISH} "If you're not sure, just click Install."
LangString DestText ${LANG_ENGLISH} "Each game gets its own folder inside the folder shown below. To install somewhere else, click Browse.$\r$\n$\r$\nIf the game is already installed in another folder, it will be moved along with its saved games and settings."
LangString DestError ${LANG_ENGLISH} "Windows doesn't allow files to be written to this folder. Please choose another one."
LangString GamesTitle ${LANG_ENGLISH} "Which games?"
LangString GamesSubtitle ${LANG_ENGLISH} "These games were found on your computer."
LangString GamesSteam ${LANG_ENGLISH} "Launch it with Play in Steam."
LangString GamesPlaced ${LANG_ENGLISH} "Steam currently launches another version. Check this box to restore the DOS version in Steam."
LangString GamesOwn ${LANG_ENGLISH} "This version is available outside Steam."
LangString GamesMissing ${LANG_ENGLISH} "It was not found in Steam."
LangString GamesFolder ${LANG_ENGLISH} "Another version of the game (choose a folder)"
LangString GamesNone ${LANG_ENGLISH} "Choose at least one game."
LangString FolderTitle ${LANG_ENGLISH} "Where is your game?"
LangString FolderSubtitle ${LANG_ENGLISH} "Choose the folder or disc containing your game."
LangString FolderText ${LANG_ENGLISH} "Click Browse, choose the folder containing your game, then click Next. This setup will look for the game in that folder and all its subfolders.$\r$\n$\r$\nIt doesn't matter which version you have. Nothing in that folder is changed; the game files are copied."
LangString Searching ${LANG_ENGLISH} "Looking for games..."
LangString NothingFound ${LANG_ENGLISH} "No game was found in this folder.$\r$\n$\r$\nPlease choose the folder containing your game. If your game is in a ZIP file, extract its contents first."
LangString OnlyModified ${LANG_ENGLISH} "A game was found in this folder, but it has been modified or is an unknown version that this setup doesn't recognize, so it can't be used.$\r$\n$\r$\nPlease choose a folder containing an original copy of the game."
LangString OnlyDamaged ${LANG_ENGLISH} "A game was found in this folder, but some of its files are damaged or incomplete, so it can't be used.$\r$\n$\r$\nPlease copy the game files again from the original, or choose another folder."
LangString FoundTitle ${LANG_ENGLISH} "This was found"
LangString FoundSubtitle ${LANG_ENGLISH} "Choose what you want to play."
LangString FoundOne ${LANG_ENGLISH} "If this is the right game, continue. Otherwise, go back and choose another folder."
LangString FoundMany ${LANG_ENGLISH} "Select the games you want to install:"
LangString DoneTitle ${LANG_ENGLISH} "All done!"
LangString DoneSteam ${LANG_ENGLISH} "From now on, just click Play in Steam. If the original version is ever restored, run this setup again.$\r$\n$\r$\n"
LangString DoneOwn ${LANG_ENGLISH} "Installed on your computer:"
LangString DoneMany ${LANG_ENGLISH} "$NewIcons games were installed on your computer."
LangString DoneDesktop ${LANG_ENGLISH} "Add a desktop shortcut"
LangString DoneStart ${LANG_ENGLISH} "Add a shortcut to the Start menu"
LangString DoneUndo ${LANG_ENGLISH} "To undo these changes, uninstall it from Settings > Apps."
LangString ImportTitle ${LANG_ENGLISH} "Your saved games"
LangString ImportSubtitle ${LANG_ENGLISH} "Continue where you left off in the old version."
LangString ImportInfo ${LANG_ENGLISH} "Saved games from the old DOS version were found. You can copy them to the new version and pick up where you left off.$\r$\n$\r$\nThe original save files won't be changed, and existing saves in the new version won't be overwritten."
LangString ImportCheck ${LANG_ENGLISH} "Import my old saved games"
LangString MusicTitle ${LANG_ENGLISH} "Music of the 3DO version"
LangString MusicSubtitle ${LANG_ENGLISH} "A 3DO version disc was also found."
LangString MusicInfo ${LANG_ENGLISH} "The 3DO version features new recordings of the same songs, which the Macintosh version can play.$\r$\n$\r$\nOnly the music is copied. You can switch between the original and 3DO music in the game: Settings > Volume > 3DO Music."
LangString MusicCheck ${LANG_ENGLISH} "Use the music of the 3DO version"
LangString MusicDone ${LANG_ENGLISH} "The Macintosh version will now play the 3DO music."
LangString MusicError ${LANG_ENGLISH} "The 3DO music couldn't be copied. The Macintosh version will use its original music instead."
LangString PlayNow ${LANG_ENGLISH} "Play now"
LangString Running ${LANG_ENGLISH} "The game is still running, or its folder is in use. Close the game and click Retry."
LangString ConfigError ${LANG_ENGLISH} "The Steam version's files couldn't be changed. $GameName was not installed."
LangString MoveError ${LANG_ENGLISH} "$GameName couldn't be moved to the new folder. It has been left where it was and hasn't been changed."
LangString CopyError ${LANG_ENGLISH} "The game files couldn't be copied. $GameName was not installed."
LangString PlaceTitle ${LANG_ENGLISH} "The Play button in Steam"
LangString PlaceSubtitle ${LANG_ENGLISH} "You can launch one of your games with Play in Steam."
LangString PlaceInfo ${LANG_ENGLISH} "If you choose a game here, it replaces the Steam version. Before that happens, the Steam version's files are packed into a single backup file. They're restored when you uninstall the game.$\r$\n$\r$\nOnly one version of a game can be in its Steam folder at a time. If you choose a different version later, it replaces the one currently there. Your saved games are kept.$\r$\n$\r$\nIf you're not sure, leave it as it is."
LangString PlaceW ${LANG_ENGLISH} "Clicking Play for Wolfenstein 3D in Steam will launch:"
LangString PlaceS ${LANG_ENGLISH} "Clicking Play for Spear of Destiny in Steam will launch:"
LangString PlaceKeep ${LANG_ENGLISH} "Leave it as it is"
LangString BackupError ${LANG_ENGLISH} "A backup of the Steam version couldn't be created. Nothing was changed, and $GameName was not installed."
LangString RestoreError ${LANG_ENGLISH} "The Steam version's files couldn't be restored from the backup. In Steam, open the game's Properties, go to Installed Files, and select Verify integrity of game files."
LangString VerifyNote ${LANG_ENGLISH} "The Steam version's original files had been manually modified before installation, so they couldn't be restored. To get them back, open the game's Properties in Steam, go to Installed Files, and select Verify integrity of game files."
LangString ListTitle ${LANG_ENGLISH} "What would you like to uninstall?"
LangString ListSubtitle ${LANG_ENGLISH} "Select every game you want to remove."
LangString ListSaves ${LANG_ENGLISH} "Also delete all saved games and settings stored in these games' folders"
LangString ConfirmText ${LANG_ENGLISH} "$GameName will be removed from the folder below. Click Uninstall to continue."
LangString ConfirmFolder ${LANG_ENGLISH} "Uninstalling"
LangString RemoveSaves ${LANG_ENGLISH} "Do you also want to delete all saved games and settings in the folder of $GameName?"

; ---------------------------------------------------------------------------
; Finding the games

; An empty file for WriteINIStr that can hold every name of a folder. Uses $0.
!macro NewIni FILE
    FileOpen $0 "${FILE}" w
    FileWriteUTF16LE /BOM $0 "$\r$\n"
    FileClose $0
!macroend

!macro CheckSteam WHICH DIR
    ${If} "${WHICH}" == "W"
        ${If} ${FileExists} "${DIR}\DOSBox\Launcher.exe"
        ${AndIf} ${FileExists} "${DIR}\DOSBox\launcher_settings.cfg"
            ${If} ${FileExists} "${DIR}\base\VSWAP.WL6"
            ${OrIf} ${FileExists} "${DIR}\${BACKUP}"
                StrCpy $R1 "1"
            ${EndIf}
        ${EndIf}
    ${Else}
        ${If} ${FileExists} "${DIR}\base\dosbox.exe"
            ${If} ${FileExists} "${DIR}\base\M1-SOD.EXE"
            ${AndIf} ${FileExists} "${DIR}\base\VSWAP.SOD"
                StrCpy $R1 "1"
            ${ElseIf} ${FileExists} "${DIR}\${BACKUP}"
                StrCpy $R1 "1"
            ${EndIf}
        ${EndIf}
    ${EndIf}
!macroend

; Chosen from the start, but not if the player has put another version in its place
!macro ChooseSteam WHICH
    ${If} $${WHICH}Mode != ""
        StrCpy $${WHICH}Do "1"
        ${If} $${WHICH}Mode == "steam"
        ${AndIfNot} ${Silent}
            ${If} ${FileExists} "$${WHICH}Steam\DOSBox\wolf3dport-game.ini"
            ${OrIf} ${FileExists} "$${WHICH}Steam\base\wolf3dport-game.ini"
                StrCpy $${WHICH}Do ""
            ${EndIf}
        ${EndIf}
    ${EndIf}
!macroend

; Sets the variables PRE.Mode and so on if the Steam version is in DIR
; The program that finds, copies and packs games. Only once, Windows can hold it for a moment after it has run.
!macro UnpackFinder
    InitPluginsDir
    ${IfNot} ${FileExists} "$PLUGINSDIR\finder.exe"
        File "/oname=$PLUGINSDIR\finder.exe" "${EXE}"
    ${EndIf}
!macroend

!macro TrySteamDir PRE WHICH DIR
    ${If} $${PRE}Mode == ""
        StrCpy $R1 ""
        !insertmacro CheckSteam "${WHICH}" "${DIR}"
        ${If} $R1 == "1"
            StrCpy $${PRE}Mode "steam"
            StrCpy $${PRE}Steam "${DIR}"
            StrCpy $${PRE}Source "${DIR}\base"
        ${EndIf}
    ${EndIf}
!macroend

; Tries the library in $0
Function TryLibrary
    ${If} $0 != ""
        !insertmacro TrySteamDir W W "$0\steamapps\common\Wolfenstein 3D"
        !insertmacro TrySteamDir S S "$0\steamapps\common\Spear of Destiny"
    ${EndIf}
FunctionEnd

; Steam writes its files in UTF-8, and NSIS would read them with the code page of the computer. Writes the file $4 in
; UTF-16 to $5, sets the error flag if that does not work. Changes $6 to $9.
Function FromUtf8
    StrCpy $9 ""
    System::Call 'kernel32::CreateFileW(w r4, i 0x80000000, i 3, p 0, i 3, i 0, p 0)p.r6'
    ${If} $6 == -1
        SetErrors
        Return
    ${EndIf}
    System::Call 'kernel32::GetFileSize(p r6, p 0)i.r7'
    ${If} $7 > 0
    ${AndIf} $7 < 1000000
        System::Alloc $7
        Pop $8
        System::Call 'kernel32::ReadFile(p r6, p r8, i r7, *i.r7, p 0)'
        System::Call 'kernel32::MultiByteToWideChar(i 65001, i 0, p r8, i r7, p 0, i 0)i.r9'
        IntOp $9 $9 * 2
        System::Alloc $9
        Exch $R9
        IntOp $9 $9 / 2
        System::Call 'kernel32::MultiByteToWideChar(i 65001, i 0, p r8, i r7, p R9, i r9)'
        IntOp $9 $9 * 2
        System::Free $8
        FileOpen $8 "$5" w
        System::Call 'kernel32::WriteFile(p r8, p R9, i r9, *i, p 0)'
        FileClose $8
        System::Free $R9
        Pop $R9
    ${EndIf}
    System::Call 'kernel32::CloseHandle(p r6)'
    ClearErrors
    ${If} $9 == ""
        SetErrors
    ${EndIf}
FunctionEnd

; Looks into the libraries of the Steam folder in $1
Function TrySteam
    ${If} $1 == ""
        Return
    ${EndIf}
    ${WordReplace} $1 "/" "\" "+" $1
    StrCpy $0 $1
    Call TryLibrary

    ; Every other drive is listed as:  "path"  "D:\\SteamLibrary"
    InitPluginsDir
    StrCpy $4 "$1\steamapps\libraryfolders.vdf"
    StrCpy $5 "$PLUGINSDIR\libraries.txt"
    Call FromUtf8
    IfErrors done
    ClearErrors
    FileOpen $2 "$PLUGINSDIR\libraries.txt" r
    IfErrors done
    next:
        ClearErrors
        FileReadUTF16LE $2 $3
        IfErrors close
        ClearErrors
        ${WordFind2X} $3 '"path"' '$\n' "E+1" $4
        IfErrors next
        ClearErrors
        ${WordFind} $4 '"' "E+2" $5
        IfErrors 0 +2
            StrCpy $5 ""
        ${WordReplace} $5 "\\" "\" "+" $5
        StrCpy $0 $5
        Call TryLibrary
        Goto next
    close:
        FileClose $2
    done:
FunctionEnd

; Looks for games in $INSTDIR and writes them to the list. Sets $Count.
Function LookAtFolder
    StrCpy $Count 0
    StrCpy $Disc ""
    ${If} $INSTDIR == ""
        Return
    ${EndIf}

    ; The folder of the Steam version, or DOSBox or base in it
    StrCpy $R3 "$WMode$SMode"
    ${GetParent} "$INSTDIR" $R2
    !insertmacro TrySteamDir W W "$INSTDIR"
    !insertmacro TrySteamDir W W "$R2"
    !insertmacro TrySteamDir S S "$INSTDIR"
    !insertmacro TrySteamDir S S "$R2"
    ${If} $R3 == ""
    ${AndIf} "$WMode$SMode" != ""
        !insertmacro ChooseSteam W
        !insertmacro ChooseSteam S
        Return
    ${EndIf}

    !insertmacro UnpackFinder
    Delete "$PLUGINSDIR\games.ini"
    ; A backslash at the end would hide the quotation mark
    StrCpy $R2 $INSTDIR "" -1
    ${If} $R2 == "\"
        StrCpy $R2 "$INSTDIR."
    ${Else}
        StrCpy $R2 $INSTDIR
    ${EndIf}
    ExecWait '"$PLUGINSDIR\finder.exe" --findgames "$R2" "$PLUGINSDIR\games.ini"'
    ReadINIStr $Count "$PLUGINSDIR\games.ini" "list" "count"
    ReadINIStr $Disc "$PLUGINSDIR\games.ini" "list" "disc"
    ${If} $Count == ""
        StrCpy $Count 0
    ${EndIf}
FunctionEnd

; A first suggestion for the folder page
!macro Suggest
    ${If} $INSTDIR != ""
    ${AndIf} ${FileExists} "$INSTDIR\*.*"
        Return
    ${EndIf}
!macroend
Function GuessFolder
    ; What was used the last time
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${NAME}" "DataSource"
    !insertmacro Suggest
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${SPEARNAME}" "DataSource"
    !insertmacro Suggest
    ; Every game of GOG
    StrCpy $0 0
    next:
        EnumRegKey $1 HKLM "Software\WOW6432Node\GOG.com\Games" $0
        ${If} $1 != ""
            IntOp $0 $0 + 1
            ReadRegStr $INSTDIR HKLM "Software\WOW6432Node\GOG.com\Games\$1" "path"
            ${If} ${FileExists} "$INSTDIR\VSWAP.*"
            ${OrIf} ${FileExists} "$INSTDIR\M1\VSWAP.*"
                Return
            ${EndIf}
            Goto next
        ${EndIf}
    StrCpy $INSTDIR "C:\WOLF3D"
    !insertmacro Suggest
    StrCpy $INSTDIR "C:\SPEAR"
    !insertmacro Suggest
    StrCpy $INSTDIR "$PROFILE\Downloads"
    !insertmacro Suggest
    StrCpy $INSTDIR "C:\"
FunctionEnd

; Sets $1 to 1 if the file $0 is this port, whatever its name is
!macro IsPort un
Function ${un}IsPort
    StrCpy $1 ""
    System::Call 'version::GetFileVersionInfoSizeW(w r0, p 0)i.r2'
    ${If} $2 == 0
    ${OrIf} $2 == "error"
        Return
    ${EndIf}
    System::Alloc $2
    Pop $3
    System::Call 'version::GetFileVersionInfoW(w r0, i 0, i r2, p r3)'
    System::Call 'version::VerQueryValueW(p r3, w "\StringFileInfo\040904B0\ProductName", *p.r4, *i.r5)i.r6'
    ${If} $6 != 0
        System::Call '*$4(&w64.r5)'
        ${If} $5 == "${NAME}"
            StrCpy $1 "1"
        ${EndIf}
    ${EndIf}
    System::Free $3
FunctionEnd
!macroend
!insertmacro IsPort ""
!insertmacro IsPort "un."

; Adds a game to installed.ini: $R0 = key and name, $R1 = version, $R2 = folder of the program, $R3 = folder of the game
Function AddInstalled
    ${VersionCompare} "$R1" "${VERSION}" $R4
    ${If} $R4 == 1
        Return                          ; newer than this setup
    ${EndIf}
    ${If} $R4 == 2
        StrCpy $InstOld "1"
    ${EndIf}
    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "name" "$R0"
    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "version" "$R1"
    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "program" "$R2"
    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "folder" "$R3"
    IntOp $InstCount $InstCount + 1
FunctionEnd

; The version of the file $R5 in $R1
Function FileVersionOf
    GetDLLVersion "$R5" $R6 $R7
    IntOp $R8 $R6 >> 16
    IntOp $R8 $R8 & 0xFFFF
    IntOp $R9 $R6 & 0xFFFF
    IntOp $R7 $R7 >> 16
    IntOp $R7 $R7 & 0xFFFF
    StrCpy $R1 "$R8.$R9.$R7"
FunctionEnd

; Sets $0 to 1 if there is an entry in the Windows settings for the folder $R3
Function HasEntry
    StrCpy $0 ""
    StrCpy $9 0
    next:
        EnumRegKey $R0 HKCU "${UNINSTKEYS}" $9
        ${If} $R0 != ""
            IntOp $9 $9 + 1
            ReadRegStr $R4 HKCU "${UNINSTKEYS}\$R0" "InstallLocation"
            ReadRegStr $R5 HKCU "${UNINSTKEYS}\$R0" "Publisher"
            ${If} $R4 == $R3
            ${AndIf} $R5 == "wierucha"
                StrCpy $0 "1"
                Return
            ${EndIf}
            Goto next
        ${EndIf}
FunctionEnd

; Every version since 1.0.0 has its entry in the Windows settings. Copies that were made by hand from the ZIP
; archive are found in Steam.
Function FindInstalled
    StrCpy $InstCount 0
    StrCpy $InstOld ""
    InitPluginsDir
    !insertmacro NewIni "$PLUGINSDIR\installed.ini"
    StrCpy $9 0
    next:
        ClearErrors
        EnumRegKey $R0 HKCU "${UNINSTKEYS}" $9
        ${If} $R0 != ""
            IntOp $9 $9 + 1
            StrCpy $R4 $R0 14 -14
            ReadRegStr $R5 HKCU "${UNINSTKEYS}\$R0" "Publisher"
            ${If} $R4 == " Classic Redux"
            ${AndIf} $R5 == "wierucha"
                ReadRegStr $R1 HKCU "${UNINSTKEYS}\$R0" "DisplayVersion"
                ReadRegStr $R3 HKCU "${UNINSTKEYS}\$R0" "InstallLocation"
                ReadRegStr $R2 HKCU "${UNINSTKEYS}\$R0" "UninstallString"
                ; "folder\wolf3dport-uninstall.exe"
                StrCpy $R2 $R2 -26 1
                ${If} ${FileExists} "$R2\wolf3dport-uninstall.exe"
                    Call AddInstalled
                ${EndIf}
            ${EndIf}
            Goto next
        ${EndIf}

    ${If} $WMode == "steam"
        StrCpy $R3 $WSteam
        Call HasEntry
        ${If} $0 == ""
        ${AndIfNot} ${FileExists} "$WSteam\DOSBox\wolf3dport-game.ini"
            StrCpy $R5 "$WSteam\DOSBox\wolf3dport.exe"
            ${IfNot} ${FileExists} "$R5"
                StrCpy $R5 "$WSteam\DOSBox\Launcher.exe"
            ${EndIf}
            StrCpy $0 $R5
            Call IsPort
            ${If} $1 == "1"
                Call FileVersionOf
                ; Until version 1.2.6 a game without Steam could take the entry
                StrCpy $R0 "${NAME}"
                ReadRegStr $0 HKCU "${UNINSTKEYS}\$R0" "InstallLocation"
                ${If} $0 != ""
                ${AndIf} $0 != $WSteam
                ${AndIf} ${FileExists} "$0\wolf3dport-uninstall.exe"
                    StrCpy $R0 "${STEAMNAME}"
                ${EndIf}
                StrCpy $R2 "$WSteam\DOSBox"
                StrCpy $R3 $WSteam
                Call AddInstalled
            ${EndIf}
        ${EndIf}
    ${EndIf}
    ${If} $SMode == "steam"
        StrCpy $R3 $SSteam
        Call HasEntry
        ${If} $0 == ""
        ${AndIfNot} ${FileExists} "$SSteam\base\wolf3dport-game.ini"
            StrCpy $R5 "$SSteam\base\dosbox.exe"
            StrCpy $0 $R5
            Call IsPort
            ${If} $1 == "1"
                Call FileVersionOf
                ; Until version 1.2.6 a game without Steam could take the entry
                StrCpy $R0 "${SPEARNAME}"
                ReadRegStr $0 HKCU "${UNINSTKEYS}\$R0" "InstallLocation"
                ${If} $0 != ""
                ${AndIf} $0 != $SSteam
                ${AndIf} ${FileExists} "$0\wolf3dport-uninstall.exe"
                    StrCpy $R0 "${STEAMSPEAR}"
                ${EndIf}
                StrCpy $R2 "$SSteam\base"
                StrCpy $R3 $SSteam
                Call AddInstalled
            ${EndIf}
        ${EndIf}
    ${EndIf}
FunctionEnd

; Where the games go that are not in Steam: next to the ones that are there already
Function GuessDest
    StrCpy $DestDir "$LOCALAPPDATA\Programs"
    ${If} $InstCount > 0
        IntOp $R4 $InstCount - 1
        ${ForEach} $R3 0 $R4 + 1
            ReadINIStr $R0 "$PLUGINSDIR\installed.ini" "$R3" "name"
            ReadINIStr $R1 "$PLUGINSDIR\installed.ini" "$R3" "program"
            ReadINIStr $R2 "$PLUGINSDIR\installed.ini" "$R3" "folder"
            ${GetFileName} "$R2" $R5
            ${If} $R1 == $R2
            ${AndIf} $R5 == $R0
                ${GetParent} "$R2" $DestDir
                Return
            ${EndIf}
        ${Next}
    ${EndIf}
FunctionEnd

Function FindSetup
    StrCpy $Choice ""
    StrCpy $Folder ""
    SetRegView 64

    ; Without windows the saves are imported unless /NOSAVES is given
    StrCpy $Import "1"
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/NOSAVES" $1
    ${IfNot} ${Errors}
        StrCpy $Import "0"
    ${EndIf}
    ; The same for the 3DO music and /NOMUSIC
    StrCpy $WithMusic "1"
    ClearErrors
    ${GetOptions} $0 "/NOMUSIC" $1
    ${IfNot} ${Errors}
        StrCpy $WithMusic ""
    ${EndIf}

    ; For tests: /WPLACE=0 puts the first game of the folder in the place of Wolfenstein 3D in Steam
    StrCpy $WPick ""
    StrCpy $SPick ""
    ClearErrors
    ${GetOptions} $0 "/WPLACE=" $1
    ${IfNot} ${Errors}
        StrCpy $WPick $1
    ${EndIf}
    ClearErrors
    ${GetOptions} $0 "/SPLACE=" $1
    ${IfNot} ${Errors}
        StrCpy $SPick $1
    ${EndIf}

    StrCpy $Updating ""

    ; /D=folder on the command line, all games in it. Nothing else is installed then.
    Call LookAtFolder
    ${If} $Count > 0
        StrCpy $Folder "1"
        StrCpy $Choice $INSTDIR
        StrCpy $WelcomeText "$(WelcomeOwn)"
        IntOp $0 $Count - 1
        ${ForEach} $1 0 $0 + 1
            WriteINIStr "$PLUGINSDIR\games.ini" "$1" "do" "1"
        ${Next}
        ${If} "$WPick$SPick" == ""
            Return
        ${EndIf}
    ${EndIf}
    ${If} "$WPick$SPick" != ""
        Goto steam
    ${EndIf}
    ${If} $WMode == ""
    ${AndIf} $SMode == ""
        steam:
        ; Steam registers every installed game here
        ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Steam App ${APPID}" "InstallLocation"
        !insertmacro TrySteamDir W W "$0"
        ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Steam App ${SPEARAPPID}" "InstallLocation"
        !insertmacro TrySteamDir S S "$0"
        ReadRegStr $1 HKCU "Software\Valve\Steam" "SteamPath"
        Call TrySteam
        ReadRegStr $1 HKLM "Software\WOW6432Node\Valve\Steam" "InstallPath"
        Call TrySteam
        StrCpy $1 "$PROGRAMFILES32\Steam"
        Call TrySteam
        ; Spear of Destiny is not sold in Steam any more, but Wolfenstein 3D comes with its first mission
        ${If} $WMode == "steam"
        ${AndIf} $SMode == ""
        ${AndIf} ${FileExists} "$WSteam\base\m1\VSWAP.SOD"
        ${AndIf} ${FileExists} "$WSteam\base\m1\VGAGRAPH.SOD"
            StrCpy $SMode "own"
            StrCpy $SSource "$WSteam\base\m1"
        ${EndIf}

        ${If} "$WPick$SPick" != ""
            Return
        ${EndIf}
        !insertmacro ChooseSteam W
        !insertmacro ChooseSteam S
    ${EndIf}

    ${If} $WMode == ""
    ${AndIf} $SMode == ""
        ; Without windows there is nobody to ask
        ${GetParameters} $0
        ClearErrors
        ${GetOptions} $0 "/UPDATE" $1
        ${If} ${Errors}
        ${AndIf} ${Silent}
            SetErrorLevel 2
            Quit
        ${EndIf}
        StrCpy $Folder "1"
        Call GuessFolder
        StrCpy $WelcomeText "$(WelcomeOwn)"
    ${Else}
        StrCpy $WelcomeText "$(WelcomeSteam)"
    ${EndIf}
FunctionEnd

Function .onInit
    Call FindSetup
    Call FindInstalled
    Call GuessDest

    ; /DEST=folder, and /UPDATE for what is installed already
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/DEST=" $1
    ${IfNot} ${Errors}
        StrCpy $DestDir $1
    ${EndIf}
    ClearErrors
    ${GetOptions} $0 "/UPDATE" $1
    ${IfNot} ${Errors}
        ${If} $InstCount == 0
            SetErrorLevel 2
            Quit
        ${EndIf}
        StrCpy $Updating "1"
    ${EndIf}
FunctionEnd

; What is installed already
Function UpdateShow
    ${If} $InstCount == 0
        Abort
    ${EndIf}
    !insertmacro MUI_HEADER_TEXT "$(UpdateTitle)" "$(UpdateSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    StrCpy $1 ""
    IntOp $4 $InstCount - 1
    ${ForEach} $5 0 $4 + 1
        ReadINIStr $2 "$PLUGINSDIR\installed.ini" "$5" "name"
        ReadINIStr $3 "$PLUGINSDIR\installed.ini" "$5" "version"
        StrCpy $1 "$1$2, version $3$\r$\n"
    ${Next}
    ${NSD_CreateFirstRadioButton} 0 2u 100% 12u "$(UpdateSame)"
    Pop $UpdateBox
    ${If} $InstOld == "1"
        ${NSD_SetText} $UpdateBox "$(UpdateOld)"
    ${EndIf}
    ; It scrolls if there are many
    nsDialogs::CreateControl "EDIT" ${WS_VISIBLE}|${WS_CHILD}|${WS_VSCROLL}|${ES_MULTILINE}|${ES_READONLY}|${ES_AUTOVSCROLL} ${WS_EX_CLIENTEDGE} 12u 17u 95% 58u "$1"
    Pop $0
    ${NSD_CreateLabel} 12u 79u 95% 12u "$(UpdateInfo)"
    Pop $0
    ${NSD_CreateAdditionalRadioButton} 0 104u 100% 12u "$(UpdateOther)"
    Pop $OtherBox
    ${If} $Updating == "0"
        ${NSD_Check} $OtherBox
    ${Else}
        ${NSD_Check} $UpdateBox
    ${EndIf}
    nsDialogs::Show
FunctionEnd

Function UpdateLeave
    ${NSD_GetState} $UpdateBox $0
    StrCpy $Updating "0"
    ${If} $0 == ${BST_CHECKED}
        StrCpy $Updating "1"
    ${EndIf}
FunctionEnd

!macro ReadBox BOX VAR
    ${NSD_GetState} ${BOX} $0
    StrCpy ${VAR} ""
    ${If} $0 == ${BST_CHECKED}
        StrCpy ${VAR} "1"
    ${EndIf}
!macroend

; What was found, with boxes to choose
!macro GameLine WHICH NAME Y
    ${NSD_CreateCheckbox} 0 ${Y}u 100% 12u "${NAME}"
    Pop $${WHICH}Box
    ${If} $${WHICH}Mode == ""
        EnableWindow $${WHICH}Box 0
        StrCpy $1 "$(GamesMissing)"
    ${ElseIf} $${WHICH}Mode == "steam"
        StrCpy $1 "$(GamesSteam)"
        ${If} ${FileExists} "$${WHICH}Steam\DOSBox\wolf3dport-game.ini"
        ${OrIf} ${FileExists} "$${WHICH}Steam\base\wolf3dport-game.ini"
            StrCpy $1 "$(GamesPlaced)"
        ${EndIf}
    ${Else}
        StrCpy $1 "$(GamesOwn)"
    ${EndIf}
    ${If} $${WHICH}Do == "1"
        ${NSD_Check} $${WHICH}Box
    ${EndIf}
    IntOp $2 ${Y} + 13
    ${NSD_CreateLabel} 13u "$2u" 95% 20u "$1"
    Pop $0
!macroend
Function GamesShow
    ${If} $Updating == "1"
        Abort
    ${EndIf}
    ${If} $WMode == ""
    ${AndIf} $SMode == ""
        Abort
    ${EndIf}
    !insertmacro MUI_HEADER_TEXT "$(GamesTitle)" "$(GamesSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    !insertmacro GameLine W "Wolfenstein 3D" 6
    !insertmacro GameLine S "Spear of Destiny" 40
    ${NSD_CreateCheckbox} 0 80u 100% 12u "$(GamesFolder)"
    Pop $FolderBox
    ${If} $Folder == "1"
        ${NSD_Check} $FolderBox
    ${EndIf}
    ${NSD_OnClick} $WBox GamesClick
    ${NSD_OnClick} $SBox GamesClick
    ${NSD_OnClick} $FolderBox GamesClick
    Push 0
    Call GamesClick
    nsDialogs::Show
FunctionEnd

; The button says Install if this is the last question, and it is gray as long as nothing is chosen
Function GamesClick
    Pop $0
    !insertmacro ReadBox $WBox $WDo
    !insertmacro ReadBox $SBox $SDo
    !insertmacro ReadBox $FolderBox $Folder
    Call HasOldSaves
    StrCpy $R8 $R9
    Call NeedsFolder
    StrCpy $1 "$(^NextBtn)"
    ${If} "$R8$R9$Folder" == ""
        StrCpy $1 "$(^InstallBtn)"
    ${EndIf}
    GetDlgItem $0 $HWNDPARENT 1
    SendMessage $0 ${WM_SETTEXT} 0 "STR:$1"
    StrCpy $1 1
    ${If} "$WDo$SDo$Folder" == ""
        StrCpy $1 0
    ${EndIf}
    EnableWindow $0 $1
FunctionEnd

; Messages of a list
!ifndef LVM_SETITEMSTATE
!define LVM_SETITEMSTATE 0x102B
!endif
!ifndef LVM_GETITEMSTATE
!define LVM_GETITEMSTATE 0x102C
!endif
!ifndef LVM_SETEXTENDEDLISTVIEWSTYLE
!define LVM_SETEXTENDEDLISTVIEWSTYLE 0x1036
!endif
!ifndef LVM_INSERTITEMW
!define LVM_INSERTITEMW 0x104D
!endif
!ifndef LVM_INSERTCOLUMNW
!define LVM_INSERTCOLUMNW 0x1061
!endif
!ifndef LVM_SETCOLUMNWIDTH
!define LVM_SETCOLUMNWIDTH 0x101E
!endif

; The same for the lists with boxes, they are looked at a few times each second. NUMBER of games, $1 is not empty if something
; else was chosen before.
!macro WatchList NUMBER
    IntOp $4 ${NUMBER} - 1
    ${ForEach} $5 0 $4 + 1
        SendMessage $List ${LVM_GETITEMSTATE} $5 0xF000 $6
        ${If} $6 == 0x2000
        ${OrIf} $6 == 8192
            StrCpy $1 "1"
        ${EndIf}
    ${Next}
    ${If} $1 != ""
        StrCpy $1 1
    ${Else}
        StrCpy $1 0
    ${EndIf}
    GetDlgItem $0 $HWNDPARENT 1
    EnableWindow $0 $1
!macroend
Function WatchFound
    StrCpy $1 "$WDo$SDo"
    !insertmacro WatchList $Count
FunctionEnd
Function un.WatchInstalled
    StrCpy $1 ""
    !insertmacro WatchList $InstCount
FunctionEnd

Function GamesLeave
    !insertmacro ReadBox $WBox $WDo
    !insertmacro ReadBox $SBox $SDo
    !insertmacro ReadBox $FolderBox $Folder
    ${If} "$WDo$SDo$Folder" == ""
        MessageBox MB_OK|MB_ICONINFORMATION "$(GamesNone)"
        Abort
    ${EndIf}
    ${If} $Folder == "1"
    ${AndIf} $Choice == ""
        Call GuessFolder
    ${EndIf}
FunctionEnd

Function FolderPre
    ${If} $Folder != "1"
    ${OrIf} $Updating == "1"
        Abort
    ${EndIf}
    ; Back from a later page
    ${If} $Choice != ""
        StrCpy $INSTDIR $Choice
    ${EndIf}
FunctionEnd

Function FolderLeave
    ; These are numbers in the old list
    StrCpy $WPick ""
    StrCpy $SPick ""
    StrCpy $Choice $INSTDIR
    Banner::show "$(Searching)"
    Call LookAtFolder
    Banner::destroy
    ${If} $Count == 0
        ReadINIStr $0 "$PLUGINSDIR\games.ini" "list" "unknown"
        ReadINIStr $1 "$PLUGINSDIR\games.ini" "list" "damaged"
        ${If} $1 == "1"
            MessageBox MB_OK|MB_ICONINFORMATION "$(OnlyDamaged)"
        ${ElseIf} $0 == "1"
            MessageBox MB_OK|MB_ICONINFORMATION "$(OnlyModified)"
        ${Else}
            MessageBox MB_OK|MB_ICONINFORMATION "$(NothingFound)"
        ${EndIf}
        Abort
    ${EndIf}
FunctionEnd

; The games in the folder, with boxes to choose
Function FoundShow
    ${If} $Folder != "1"
    ${OrIf} $Count == 0
    ${OrIf} $Updating == "1"
        Abort
    ${EndIf}
    !insertmacro MUI_HEADER_TEXT "$(FoundTitle)" "$(FoundSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    ${If} $Count == 1
        ReadINIStr $1 "$PLUGINSDIR\games.ini" "0" "label"
        ${NSD_CreateLabel} 0 6u 100% 24u "$1"
        Pop $0
        CreateFont $1 "$(^Font)" "11" "700"
        SendMessage $0 ${WM_SETFONT} $1 0
        ${NSD_CreateLabel} 0 40u 100% 12u "$(FoundOne)"
        Pop $0
    ${Else}
        ${NSD_CreateLabel} 0 0 100% 12u "$(FoundMany)"
        Pop $0
        ; A list with boxes: report, one selection, no header
        nsDialogs::CreateControl "SysListView32" ${WS_VISIBLE}|${WS_CHILD}|${WS_TABSTOP}|0x4005 ${WS_EX_CLIENTEDGE} 0 14u 100% 124u ""
        Pop $List
        SendMessage $List ${LVM_SETEXTENDEDLISTVIEWSTYLE} 0x24 0x24
        System::Call '*(i 2, i 0, i 600, i 0, p 0, i 0, i 0, i 0, i 0, i 0, i 0, i 0, i 0)p.r3'
        SendMessage $List ${LVM_INSERTCOLUMNW} 0 $3
        System::Free $3
        IntOp $4 $Count - 1
        ${ForEach} $5 0 $4 + 1
            ReadINIStr $6 "$PLUGINSDIR\games.ini" "$5" "label"
            System::Call '*(&w1024 "$6")p.r7'
            System::Call '*(i 1, i r5, i 0, i 0, i 0, i 0, p r7, i 0, i 0, p 0, i 0, i 0, i 0, i 0, p 0, p 0, i 0, i 0)p.r3'
            SendMessage $List ${LVM_INSERTITEMW} 0 $3
            System::Free $3
            System::Free $7
            ReadINIStr $6 "$PLUGINSDIR\games.ini" "$5" "do"
            ${If} $6 == "1"
                Push "0x2000"
            ${Else}
                Push "0x1000"
            ${EndIf}
            Pop $6
            System::Call '*(i 0, i 0, i 0, i $6, i 0xF000, i 0, p 0, i 0, i 0, p 0, i 0, i 0, i 0, i 0, p 0, p 0, i 0, i 0)p.r3'
            SendMessage $List ${LVM_SETITEMSTATE} $5 $3
            System::Free $3
        ${Next}
        SendMessage $List ${LVM_SETCOLUMNWIDTH} 0 -1
        Call WatchFound
        ${NSD_CreateTimer} WatchFound 150
    ${EndIf}
    nsDialogs::Show
FunctionEnd

Function FoundLeave
    StrCpy $1 ""
    IntOp $4 $Count - 1
    ${ForEach} $5 0 $4 + 1
        ${If} $Count == 1
            StrCpy $6 1
        ${Else}
            SendMessage $List ${LVM_GETITEMSTATE} $5 0xF000 $6
            IntOp $6 $6 >> 13
        ${EndIf}
        WriteINIStr "$PLUGINSDIR\games.ini" "$5" "do" "$6"
        ${If} $6 == 1
            StrCpy $1 "1"
        ${EndIf}
    ${Next}
    ${If} "$1$WDo$SDo" == ""
        MessageBox MB_OK|MB_ICONINFORMATION "$(GamesNone)"
        Abort
    ${EndIf}
FunctionEnd

; Sets $R9 if there are saved games of the DOS version
Function HasOldSaves
    StrCpy $R9 ""
    ${If} $Updating == "1"
        Return
    ${EndIf}
    ${If} "$WDo$WPick" == "1"
    ${AndIf} ${FileExists} "$WSource\SAVEGAM?.WL6"
        StrCpy $R9 "1"
    ${EndIf}
    ${If} "$SDo$SPick" == "1"
    ${AndIf} ${FileExists} "$SSource\SAVEGAM?.SOD"
        StrCpy $R9 "1"
    ${EndIf}
    ${If} $Folder == "1"
    ${AndIf} $Count > 0
        IntOp $R4 $Count - 1
        ${ForEach} $R3 0 $R4 + 1
            ReadINIStr $R1 "$PLUGINSDIR\games.ini" "$R3" "do"
            ReadINIStr $R2 "$PLUGINSDIR\games.ini" "$R3" "saves"
            ${If} "$R1$R2" == "11"
                StrCpy $R9 "1"
            ${EndIf}
        ${Next}
    ${EndIf}
FunctionEnd

; Sets $R9 if there is a disc of the 3DO version for a chosen Macintosh version
Function HasDisc
    StrCpy $R9 ""
    ${If} $Updating == "1"
        Return
    ${EndIf}
    ${If} $Folder == "1"
    ${AndIf} $Count > 0
    ${AndIf} $Disc != ""
        IntOp $R4 $Count - 1
        ${ForEach} $R3 0 $R4 + 1
            ReadINIStr $R1 "$PLUGINSDIR\games.ini" "$R3" "do"
            ReadINIStr $R2 "$PLUGINSDIR\games.ini" "$R3" "title"
            StrCpy $R2 $R2 24
            ${If} $R1 == "1"
            ${AndIf} $R2 == "Wolfenstein 3D Macintosh"
                StrCpy $R9 "1"
            ${EndIf}
        ${Next}
    ${EndIf}
FunctionEnd

; One line of the page below: a list with all chosen games. $R7 = the choice up to now
!macro PlaceLine WHICH Y
    ${If} $${WHICH}Mode == "steam"
        ${NSD_CreateLabel} 0 ${Y}u 100% 10u "$(Place${WHICH})"
        Pop $0
        IntOp $1 ${Y} + 11
        ${NSD_CreateDropList} 0 $1u 100% 80u ""
        Pop $${WHICH}List
        ${NSD_CB_AddString} $${WHICH}List "$(PlaceKeep)"
        StrCpy $R6 0
        StrCpy $R7 0
        IntOp $4 $Count - 1
        ${ForEach} $5 0 $4 + 1
            ReadINIStr $2 "$PLUGINSDIR\games.ini" "$5" "do"
            ReadINIStr $3 "$PLUGINSDIR\games.ini" "$5" "label"
            Call CanTakePlace
            ${If} "$2$R9" == "11"
                ${NSD_CB_AddString} $${WHICH}List "$3"
                IntOp $R6 $R6 + 1
                WriteINIStr "$PLUGINSDIR\games.ini" "place" "$R6" "$5"
                ${If} $${WHICH}Pick == $5
                    StrCpy $R7 $R6
                ${EndIf}
            ${EndIf}
        ${Next}
        SendMessage $${WHICH}List ${CB_SETCURSEL} $R7 0
    ${EndIf}
!macroend

; Sets $R9 to 1 if game $5 can take the place of one in Steam: everything except Rise of the Triad
Function CanTakePlace
    StrCpy $R9 "1"
    ReadINIStr $0 "$PLUGINSDIR\games.ini" "$5" "title"
    StrCpy $0 $0 17
    ${If} $0 == "Rise of the Triad"
        StrCpy $R9 ""
    ${EndIf}
FunctionEnd

Function PlaceShow
    ${If} $Folder != "1"
    ${OrIf} $Count == 0
    ${OrIf} $Updating == "1"
        StrCpy $WPick ""
        StrCpy $SPick ""
        Abort
    ${EndIf}
    StrCpy $8 ""
    IntOp $4 $Count - 1
    ${ForEach} $5 0 $4 + 1
        ReadINIStr $2 "$PLUGINSDIR\games.ini" "$5" "do"
        Call CanTakePlace
        ${If} "$2$R9" == "11"
            StrCpy $8 "1"
        ${ElseIf} $WPick == $5
            StrCpy $WPick ""
        ${EndIf}
        ${If} $2 != "1"
        ${AndIf} $SPick == $5
            StrCpy $SPick ""
        ${EndIf}
    ${Next}
    ${If} $8 == ""
        Abort
    ${EndIf}
    ${If} $WMode != "steam"
    ${AndIf} $SMode != "steam"
        Abort
    ${EndIf}

    !insertmacro MUI_HEADER_TEXT "$(PlaceTitle)" "$(PlaceSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    ${NSD_CreateLabel} 0 0 100% 74u "$(PlaceInfo)"
    Pop $0
    !insertmacro PlaceLine W 78
    !insertmacro PlaceLine S 109
    nsDialogs::Show
FunctionEnd

!macro PlaceRead WHICH
    StrCpy $${WHICH}Pick ""
    ${If} $${WHICH}Mode == "steam"
        SendMessage $${WHICH}List ${CB_GETCURSEL} 0 0 $1
        ${If} $1 > 0
            ReadINIStr $${WHICH}Pick "$PLUGINSDIR\games.ini" "place" "$1"
        ${EndIf}
    ${EndIf}
!macroend
Function PlaceLeave
    !insertmacro PlaceRead W
    !insertmacro PlaceRead S
FunctionEnd

Function MusicShow
    Call HasDisc
    ${If} $R9 == ""
        Abort
    ${EndIf}

    !insertmacro MUI_HEADER_TEXT "$(MusicTitle)" "$(MusicSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    ${NSD_CreateLabel} 0 0 100% 58u "$(MusicInfo)"
    Pop $0
    ${NSD_CreateCheckbox} 0 66u 100% 12u "$(MusicCheck)"
    Pop $MusicBox
    ${If} $WithMusic == "1"
        ${NSD_Check} $MusicBox
    ${EndIf}
    nsDialogs::Show
FunctionEnd

Function MusicLeave
    !insertmacro ReadBox $MusicBox $WithMusic
FunctionEnd

Function ImportShow
    Call HasOldSaves
    ${If} $R9 == ""
        Abort
    ${EndIf}

    !insertmacro MUI_HEADER_TEXT "$(ImportTitle)" "$(ImportSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    ${NSD_CreateLabel} 0 0 100% 50u "$(ImportInfo)"
    Pop $0
    ${NSD_CreateCheckbox} 0 58u 100% 12u "$(ImportCheck)"
    Pop $ImportBox
    ${If} $Import == "1"
        ${NSD_Check} $ImportBox
    ${EndIf}
    Call NeedsFolder
    ${If} $R9 == ""
        GetDlgItem $0 $HWNDPARENT 1
        SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
    ${EndIf}
    nsDialogs::Show
FunctionEnd

Function ImportLeave
    !insertmacro ReadBox $ImportBox $Import
FunctionEnd

; Sets $R9 if a game is chosen that is not in Steam
Function NeedsFolder
    StrCpy $R9 ""
    ${If} $Updating == "1"
        Return
    ${EndIf}
    ${If} $SDo == "1"
    ${AndIf} $SMode == "own"
        StrCpy $R9 "1"
    ${EndIf}
    ${If} $Folder == "1"
    ${AndIf} $Count > 0
        IntOp $R4 $Count - 1
        ${ForEach} $R3 0 $R4 + 1
            ReadINIStr $R1 "$PLUGINSDIR\games.ini" "$R3" "do"
            ${If} $R1 == "1"
            ${AndIf} $WPick != $R3
            ${AndIf} $SPick != $R3
                StrCpy $R9 "1"
            ${EndIf}
        ${Next}
    ${EndIf}
FunctionEnd

Function DestPre
    Call NeedsFolder
    ${If} $R9 == ""
        Abort
    ${EndIf}
FunctionEnd

; Is it allowed to write there? The setup has no administrator rights, so it cannot use Program Files.
Function DestLeave
    StrCpy $0 $DestDir "" -1
    ${If} $0 == "\"
        StrCpy $DestDir $DestDir -1
    ${EndIf}
    StrCpy $1 ""
    ${IfNot} ${FileExists} "$DestDir\*.*"
        StrCpy $1 "1"
    ${EndIf}
    ClearErrors
    CreateDirectory "$DestDir\classic-redux-test"
    ${If} ${Errors}
    ${OrIfNot} ${FileExists} "$DestDir\classic-redux-test\*.*"
        MessageBox MB_OK|MB_ICONINFORMATION "$(DestError)"
        Abort
    ${EndIf}
    RMDir "$DestDir\classic-redux-test"
    ${If} $1 == "1"
        RMDir "$DestDir"                ; comes back with the first game
    ${EndIf}
FunctionEnd

; The title has only one line, so the text can start higher and gets the rest of the page
Function WelcomeShow
    System::Call '*(i 120, i 32, i 315, i 191)p.r3'
    System::Call 'user32::MapDialogRect(p $HWNDPARENT, p r3)'
    System::Call '*$3(i.r4, i.r5, i.r6, i.r7)'
    System::Free $3
    IntOp $6 $6 - $4
    IntOp $7 $7 - $5
    System::Call 'user32::SetWindowPos(p $mui.WelcomePage.Text, p 0, i r4, i r5, i r6, i r7, i 4)'
FunctionEnd

; With several games nobody knows which one would start
Function DoneShow
    ${NSD_CreateCheckbox} 120u 0 195u 10u "$(DoneStart)"
    Pop $StartBox
    SetCtlColors $StartBox "" "ffffff"
    ; An update does not bring back what the player has deleted
    ${If} $Updating == "1"
        ${NSD_Uncheck} $mui.FinishPage.ShowReadme
    ${Else}
        ${NSD_Check} $StartBox
    ${EndIf}
    ; The boxes go to the bottom of the page and the text gets the room above them
    System::Call '*(i, i, i, i)p.r3'
    System::Call 'user32::GetWindowRect(p $mui.FinishPage, p r3)'
    System::Call '*$3(i.r0, i.r1, i, i.r2)'
    IntOp $2 $2 - $1                    ; height of the page
    System::Call 'user32::GetWindowRect(p $mui.FinishPage.ShowReadme, p r3)'
    System::Call '*$3(i.r5, i.r6, i, i.r8)'
    IntOp $5 $5 - $0
    IntOp $8 $8 - $6                    ; height of a box
    IntOp $4 $8 * 2
    IntOp $4 $2 - $4
    System::Call 'user32::SetWindowPos(p $StartBox, p 0, i r5, i r4, i 0, i 0, i 5)'
    IntOp $4 $4 - $8
    IntOp $4 $4 - 4
    System::Call 'user32::SetWindowPos(p $mui.FinishPage.ShowReadme, p 0, i r5, i r4, i 0, i 0, i 5)'
    ${If} $GamesDone > 1
        ${NSD_Uncheck} $mui.FinishPage.Run
        ShowWindow $mui.FinishPage.Run ${SW_HIDE}
    ${Else}
        IntOp $4 $4 - $8
        IntOp $4 $4 - 4
        System::Call 'user32::SetWindowPos(p $mui.FinishPage.Run, p 0, i r5, i r4, i 0, i 0, i 5)'
    ${EndIf}
    System::Call 'user32::GetWindowRect(p $mui.FinishPage.Text, p r3)'
    System::Call '*$3(i.r5, i.r6, i.r7, i)'
    System::Free $3
    IntOp $7 $7 - $5
    IntOp $6 $6 - $1
    IntOp $4 $4 - $6
    IntOp $4 $4 - 6
    System::Call 'user32::SetWindowPos(p $mui.FinishPage.Text, p 0, i 0, i 0, i r7, i r4, i 6)'
FunctionEnd

Function DoneLeave
    ${NSD_GetState} $StartBox $0
    ${If} $0 == ${BST_CHECKED}
        StrCpy $LinkDesk ""
        StrCpy $LinkStart "1"
        Call CreateLinks
    ${EndIf}
FunctionEnd

; The game that was installed
Function StartGame
    ${If} $SteamStart != ""
        ExecShell "open" "steam://rungameid/$SteamStart"
        Return
    ${EndIf}
    SetOutPath $FirstOwn
    Exec '"$FirstOwn\wolf3dport.exe"'
FunctionEnd

; ---------------------------------------------------------------------------
; The Steam launcher of Wolfenstein 3D starts the program after BinaryPath= in launcher_settings.cfg.
; Sets it to $R0. All other lines stay as they are. Sets the error flag on failure.

!macro SetBinaryPath un
Function ${un}SetBinaryPath
    ClearErrors
    FileOpen $1 "$INSTDIR\DOSBox\launcher_settings.cfg" r
    IfErrors failed
    FileOpen $2 "$INSTDIR\DOSBox\launcher_settings.tmp" w
    IfErrors failedclose
    StrCpy $4 ""
    loop:
        ClearErrors
        FileRead $1 $3
        IfErrors end
        StrCpy $5 $3 11
        ${If} $5 == "BinaryPath="
            StrCpy $3 "BinaryPath=$R0$\r$\n"
            StrCpy $4 "1"
        ${EndIf}
        FileWrite $2 $3
        Goto loop
    end:
    FileClose $1
    FileClose $2
    ${If} $4 != "1"
        Delete "$INSTDIR\DOSBox\launcher_settings.tmp"
        Goto failed
    ${EndIf}
    ClearErrors
    CopyFiles /SILENT "$INSTDIR\DOSBox\launcher_settings.tmp" "$INSTDIR\DOSBox\launcher_settings.cfg"
    IfErrors failed
    Delete "$INSTDIR\DOSBox\launcher_settings.tmp"
    ClearErrors
    Return
    failedclose:
        FileClose $1
    failed:
        SetErrors
FunctionEnd
!macroend
!insertmacro SetBinaryPath ""
!insertmacro SetBinaryPath "un."

; Another version in the place of the one in Steam has its name in wolf3dport-game.ini. Its saved games stay in a folder
; with its name when it goes. $INSTDIR = folder in Steam, $ProgDir = folder of the program, $R8 is not empty if the files of
; the Steam version could not be restored.
!macro RemovePlaced un
Function ${un}RemovePlaced
    StrCpy $R8 ""
    ReadINIStr $OldName "$ProgDir\wolf3dport-game.ini" "game" "name"
    ${If} $OldName != ""
        RMDir "$ProgDir\saves"                ; if there are none
        ${If} ${FileExists} "$ProgDir\saves\*.*"
            ClearErrors
            ${If} ${FileExists} "$ProgDir\saves of $OldName\*.*"
                CopyFiles /SILENT "$ProgDir\saves\*.*" "$ProgDir\saves of $OldName"
                ${IfNot} ${Errors}
                    RMDir /r "$ProgDir\saves"
                ${EndIf}
            ${Else}
                Rename "$ProgDir\saves" "$ProgDir\saves of $OldName"
            ${EndIf}
        ${EndIf}
        RMDir /r "$ProgDir\game"
        Delete "$ProgDir\Music\Song*"
        RMDir "$ProgDir\Music"
        Delete "$ProgDir\wolf3dport-game.ini"
        Delete "$ProgDir\wolf3dport-restore.exe"
        Delete "$DESKTOP\$OldName.url"
        Delete "$SMPROGRAMS\$OldName.url"
        DeleteRegKey HKCU "${UNINSTKEYS}\$OldName"
    ${EndIf}
FunctionEnd
!macroend
!insertmacro RemovePlaced ""
!insertmacro RemovePlaced "un."

!macro RestoreSteam un
Function ${un}RestoreSteam
    StrCpy $R8 ""
    ${If} ${FileExists} "$INSTDIR\${BACKUP}"
        ClearErrors
        ExecWait '"$PLUGINSDIR\finder.exe" --restore "$INSTDIR" "$INSTDIR\${BACKUP}"' $0
        ${If} ${Errors}
        ${OrIf} $0 != 0
            StrCpy $R8 "1"
            MessageBox MB_OK|MB_ICONSTOP "$(RestoreError)" /SD IDOK
        ${Else}
            Delete "$INSTDIR\${BACKUP}"
        ${EndIf}
    ${ElseIf} $OldName != ""
    ${AndIfNot} ${FileExists} "$INSTDIR\base\VSWAP.*"
        ; Somebody has deleted the backup
        StrCpy $R8 "1"
        MessageBox MB_OK|MB_ICONSTOP "$(RestoreError)" /SD IDOK
    ${EndIf}
FunctionEnd
!macroend
!insertmacro RestoreSteam ""
!insertmacro RestoreSteam "un."

; Everything of the own mode except the saves
!macro RemoveOwn un
Function ${un}RemoveOwn
    Delete "$INSTDIR\wolf3dport.exe"
    Delete "$INSTDIR\wolf3dport-license.txt"
    ; Only the copies are in this folder
    ${If} ${FileExists} "$INSTDIR\wolf3dport-uninstall.exe"
    ${OrIf} "$INSTDIR" == "$Target"
        RMDir /r "$INSTDIR\game"
        Delete "$INSTDIR\Music\Song*"
        RMDir "$INSTDIR\Music"
    ${EndIf}
    Call ${un}RemoveOldData
    Delete "$DESKTOP\$GameName.lnk"
    Delete "$SMPROGRAMS\$GameName.lnk"
FunctionEnd
!macroend
!macro DeleteData EXT
    Delete "$INSTDIR\VSWAP.${EXT}"
    Delete "$INSTDIR\GAMEMAPS.${EXT}"
    Delete "$INSTDIR\MAPTEMP.${EXT}"
    Delete "$INSTDIR\MAPHEAD.${EXT}"
    Delete "$INSTDIR\VGAHEAD.${EXT}"
    Delete "$INSTDIR\VGAGRAPH.${EXT}"
    Delete "$INSTDIR\VGADICT.${EXT}"
    Delete "$INSTDIR\AUDIOHED.${EXT}"
    Delete "$INSTDIR\AUDIOT.${EXT}"
    Delete "$INSTDIR\HELPART.${EXT}"
    Delete "$INSTDIR\ORDERART.${EXT}"
    Delete "$INSTDIR\DEMO0.${EXT}"
    Delete "$INSTDIR\DEMO1.${EXT}"
!macroend
; Until version 1.2.6 the game was not in a folder of its own
!macro RemoveOldData un
Function ${un}RemoveOldData
    Delete "$INSTDIR\WOLF3D.EXE"
    Delete "$INSTDIR\WOLF1V.EXE"
    Delete "$INSTDIR\SPEAR.EXE"
    !insertmacro DeleteData WL6
    !insertmacro DeleteData WL3
    !insertmacro DeleteData WL1
    !insertmacro DeleteData SOD
    !insertmacro DeleteData SD1
    !insertmacro DeleteData SD2
    !insertmacro DeleteData SD3
    !insertmacro DeleteData SDM
FunctionEnd
!macroend
!insertmacro RemoveOldData ""
!insertmacro RemoveOldData "un."
!insertmacro RemoveOwn "un."

; Moves the game from $R9 to $Target, $R9 is empty if that did not work
Function MoveGame
    ; A running game cannot be changed
    retry:
    ClearErrors
    FileOpen $0 "$R9\wolf3dport.exe" a
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        StrCpy $R9 ""
        Return
    ${EndIf}
    FileClose $0

    SetOutPath $TEMP
    CreateDirectory "$DestDir"
    ClearErrors
    ${IfNot} ${FileExists} "$Target\*.*"
        Rename "$R9" "$Target"
        ${IfNot} ${Errors}
            Return
        ${EndIf}
    ${EndIf}
    ; Another drive
    ClearErrors
    CreateDirectory "$Target"
    CopyFiles /SILENT "$R9\*.*" "$Target"
    ${If} ${Errors}
    ${OrIfNot} ${FileExists} "$Target\wolf3dport.exe"
        StrCpy $R9 ""
        Return
    ${EndIf}
    RMDir /r "$R9"
FunctionEnd

; NSIS takes only a number for the icon, not a variable. $1 = 1 for the desktop, $2 = 1 for the Start menu
!macro ShortCuts Number
    ${If} $Icon == ${Number}
        ${If} $1 == "1"
            CreateShortCut "$DESKTOP\$GameName.lnk" "$ProgDir\wolf3dport.exe" "" "$ProgDir\wolf3dport.exe" ${Number}
        ${EndIf}
        ${If} $2 == "1"
            CreateShortCut "$SMPROGRAMS\$GameName.lnk" "$ProgDir\wolf3dport.exe" "" "$ProgDir\wolf3dport.exe" ${Number}
        ${EndIf}
    ${EndIf}
!macroend
Function MakeShortCuts
    SetOutPath $ProgDir                 ; becomes the working folder
    !insertmacro ShortCuts 0
    !insertmacro ShortCuts 1
    !insertmacro ShortCuts 2
    !insertmacro ShortCuts 3
    !insertmacro ShortCuts 4
    !insertmacro ShortCuts 5
    !insertmacro ShortCuts 6
FunctionEnd

; The ones that are there already, not the ones that the player has deleted
Function RenewShortcuts
    StrCpy $1 ""
    ${If} ${FileExists} "$DESKTOP\$GameName.lnk"
        StrCpy $1 "1"
    ${EndIf}
    StrCpy $2 ""
    ${If} ${FileExists} "$SMPROGRAMS\$GameName.lnk"
        StrCpy $2 "1"
    ${EndIf}
    Call MakeShortCuts
FunctionEnd

; The game was installed, the last page asks for shortcuts on the desktop and in the Start menu. In Steam it has to start with Steam.
Function RememberShortcut
    StrCpy $0 ""
    ${If} $ProgDir != $Target
        StrCpy $0 ${APPID}
        ${If} $Program == "dosbox.exe"
            StrCpy $0 ${SPEARAPPID}
        ${EndIf}
    ${EndIf}
    WriteINIStr "$PLUGINSDIR\shortcuts.ini" "$LinkCount" "name" "$GameName"
    WriteINIStr "$PLUGINSDIR\shortcuts.ini" "$LinkCount" "folder" "$ProgDir"
    WriteINIStr "$PLUGINSDIR\shortcuts.ini" "$LinkCount" "program" "$Program"
    WriteINIStr "$PLUGINSDIR\shortcuts.ini" "$LinkCount" "icon" "$Icon"
    WriteINIStr "$PLUGINSDIR\shortcuts.ini" "$LinkCount" "steam" "$0"
    IntOp $LinkCount $LinkCount + 1
FunctionEnd

!macro SteamLink FOLDER
    WriteINIStr "${FOLDER}\$GameName.url" "InternetShortcut" "URL" "steam://rungameid/$0"
    WriteINIStr "${FOLDER}\$GameName.url" "InternetShortcut" "IconFile" "$ProgDir\$Program"
    WriteINIStr "${FOLDER}\$GameName.url" "InternetShortcut" "IconIndex" "$Icon"
    ; These files have the code page of the computer. For other letters Windows uses a second section in UTF-7.
    ReadINIStr $3 "${FOLDER}\$GameName.url" "InternetShortcut" "IconFile"
    StrCpy $4 "$ProgDir\$Program"
    ${If} $3 != $4
        System::Call 'kernel32::WideCharToMultiByte(i 65000, i 0, w r4, i -1, m .r5, i 1024, p 0, p 0)'
        WriteINIStr "${FOLDER}\$GameName.url" "InternetShortcut.W" "IconFile" "$5"
        WriteINIStr "${FOLDER}\$GameName.url" "InternetShortcut.W" "IconIndex" "$Icon"
    ${EndIf}
!macroend
Function DesktopShortcuts
    StrCpy $LinkDesk "1"
    StrCpy $LinkStart ""
    Call CreateLinks
FunctionEnd
Function CreateLinks
    ${If} $LinkCount == 0
        Return
    ${EndIf}
    IntOp $LastGame $LinkCount - 1
    ${ForEach} $ThisGame 0 $LastGame + 1
        ReadINIStr $GameName "$PLUGINSDIR\shortcuts.ini" "$ThisGame" "name"
        ReadINIStr $ProgDir "$PLUGINSDIR\shortcuts.ini" "$ThisGame" "folder"
        ReadINIStr $Program "$PLUGINSDIR\shortcuts.ini" "$ThisGame" "program"
        ReadINIStr $Icon "$PLUGINSDIR\shortcuts.ini" "$ThisGame" "icon"
        ReadINIStr $0 "$PLUGINSDIR\shortcuts.ini" "$ThisGame" "steam"
        ${If} $0 != ""
            ${If} $LinkDesk == "1"
                !insertmacro SteamLink "$DESKTOP"
            ${EndIf}
            ${If} $LinkStart == "1"
                !insertmacro SteamLink "$SMPROGRAMS"
            ${EndIf}
        ${Else}
            StrCpy $1 $LinkDesk
            StrCpy $2 $LinkStart
            Call MakeShortCuts
        ${EndIf}
    ${Next}
    SetOutPath $TEMP
FunctionEnd

; Sets Icon for the game with the name GameName, the numbers are the order in dist/wolf3dport.rc.
Function ChooseIcon
    StrCpy $Icon 0
    StrCpy $0 $GameName 5
    ${If} $0 == "Spear"
        StrCpy $Icon 1
    ${EndIf}
    StrCpy $0 $GameName 14 15           ; behind "Wolfenstein 3D "
    StrCpy $1 $0 4
    StrCpy $2 $0 9
    ${If} $2 == "Macintosh"
        StrCpy $Icon 2
    ${ElseIf} $2 == "Prototype"
        StrCpy $Icon 5
    ${EndIf}
    ${If} $1 == "SNES"
        StrCpy $Icon 3
    ${ElseIf} $1 == "PC-9"
        StrCpy $Icon 4
    ${EndIf}
    StrCpy $0 $GameName 21
    ${If} $0 == "Spear of Destiny Beta"
        StrCpy $Icon 5
    ${EndIf}
    StrCpy $0 $GameName 17
    ${If} $0 == "Rise of the Triad"
        StrCpy $Icon 6
    ${EndIf}
FunctionEnd

; A game could not be installed in the place of the one in Steam: everything as it was in Steam
Function UndoPlace
    SetOutPath $TEMP
    ${If} $Program == "dosbox.exe"
        Delete "$ProgDir\dosbox.exe"
        Rename "$ProgDir\dosbox-original.exe" "$ProgDir\dosbox.exe"
    ${Else}
        StrCpy $R0 "dosbox.exe"
        Call SetBinaryPath
        Delete "$ProgDir\wolf3dport.exe"
        Delete "$ProgDir\launcher_settings.cfg.bak"
    ${EndIf}
    RMDir /r "$INSTDIR\${NEWGAME}"
    Delete "$ProgDir\wolf3dport-license.txt"
    Delete "$ProgDir\wolf3dport-uninstall.exe"
    WriteINIStr "$ProgDir\wolf3dport-game.ini" "game" "name" "$GameName"
    Call RemovePlaced
    Call RestoreSteam
    StrCpy $R8 "1"
FunctionEnd

; Another entry in the Windows settings for the folder in Steam
!macro DropEntry TITLE
    ReadRegStr $0 HKCU "${UNINSTKEYS}\${TITLE}" "InstallLocation"
    ${If} $0 == $INSTDIR
    ${AndIf} $GameName != "${TITLE}"
        Delete "$DESKTOP\${TITLE}.url"
        Delete "$SMPROGRAMS\${TITLE}.url"
        DeleteRegKey HKCU "${UNINSTKEYS}\${TITLE}"
    ${EndIf}
!macroend

; Installs the game of the variables Mode, Source, Kind, Target, ProgDir, Program, GameName, UninstKey and Icon.
; $R8 is not empty if it did not work.
Function InstallGame
    StrCpy $R8 "1"
    StrCpy $INSTDIR $Target

    ; It is installed in another folder and the player wants it here now
    ${If} $Mode == "own"
        ReadRegStr $R9 HKCU "$UninstKey" "InstallLocation"
        ${If} $R9 != ""
        ${AndIf} $R9 != $Target
        ${AndIf} ${FileExists} "$R9\wolf3dport.exe"
        ${AndIf} ${FileExists} "$R9\wolf3dport-uninstall.exe"
            Call MoveGame
            ${If} $R9 == ""
                MessageBox MB_OK|MB_ICONSTOP "$(MoveError)" /SD IDOK
                SetErrorLevel 7
                Return
            ${EndIf}
            ReadRegStr $0 HKCU "$UninstKey" "NewFolder"
            ${If} $0 == "1"
                ${GetParent} "$R9" $0
                RMDir "$0"                  ; only if nothing else is in it
                DeleteRegValue HKCU "$UninstKey" "NewFolder"
            ${EndIf}
            ; The files can come from the folder that was just moved
            StrLen $0 "$R9\"
            StrCpy $1 $Source $0
            ${If} $1 == "$R9\"
                StrCpy $1 $Source "" $0
                StrCpy $Source "$Target\$1"
            ${EndIf}
        ${EndIf}
    ${EndIf}

    ; First a copy of the game. The files can be in a folder that is packed or replaced later, and nothing was changed
    ; yet if it does not work.
    ${If} $Mode == "own"
    ${OrIf} $Mode == "place"
        !insertmacro UnpackFinder
        CreateDirectory "$INSTDIR"
        RMDir /r "$INSTDIR\${NEWGAME}"
        ClearErrors
        ExecWait '"$PLUGINSDIR\finder.exe" --copygame "$Kind" "$Source" "$INSTDIR\${NEWGAME}"' $0
        ${If} ${Errors}
        ${OrIf} $0 != 0
            RMDir /r "$INSTDIR\${NEWGAME}"
            RMDir "$INSTDIR"
            MessageBox MB_OK|MB_ICONSTOP "$(CopyError)" /SD IDOK
            SetErrorLevel 6
            Return
        ${EndIf}
    ${EndIf}

    ${If} $Mode != "own"
    ${AndIf} $Mode != "update"
    ${AndIf} $Updating != "1"
        !insertmacro UnpackFinder
        ; A running game cannot be changed
        retryplace:
        ClearErrors
        ${If} ${FileExists} "$ProgDir\$Program"
            FileOpen $0 "$ProgDir\$Program" a
            ${If} ${Errors}
                MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retryplace
                RMDir /r "$INSTDIR\${NEWGAME}"
                SetErrorLevel 3
                Return
            ${EndIf}
            FileClose $0
        ${EndIf}
        ; The backup did not work once and Steam has brought the files back
        ${If} ${FileExists} "$INSTDIR\${BACKUP}"
        ${AndIfNot} ${FileExists} "$ProgDir\wolf3dport-game.ini"
        ${AndIf} ${FileExists} "$INSTDIR\base\VSWAP.*"
            Delete "$INSTDIR\${OLDBACKUP}"
            Rename "$INSTDIR\${BACKUP}" "$INSTDIR\${OLDBACKUP}"
        ${EndIf}
        ${If} $Mode == "place"
            ${IfNot} ${FileExists} "$INSTDIR\${BACKUP}"
                ${GetFileName} "$ProgDir" $1
                ClearErrors
                ExecWait '"$PLUGINSDIR\finder.exe" --backup "$INSTDIR" "$1" "$INSTDIR\${BACKUP}"' $0
                ${If} ${Errors}
                ${OrIf} $0 != 0
                    RMDir /r "$INSTDIR\${NEWGAME}"
                    MessageBox MB_OK|MB_ICONSTOP "$(BackupError)" /SD IDOK
                    SetErrorLevel 8
                    Return
                ${EndIf}
            ${EndIf}
            ReadINIStr $OldName "$ProgDir\wolf3dport-game.ini" "game" "name"
            ${If} $OldName != $GameName
                Call RemovePlaced
                ; Its saved games from the last time
                ${If} ${FileExists} "$ProgDir\saves of $GameName\*.*"
                    Rename "$ProgDir\saves of $GameName" "$ProgDir\saves"
                ${EndIf}
            ${EndIf}
        ${ElseIf} ${FileExists} "$INSTDIR\${BACKUP}"
        ${OrIf} ${FileExists} "$ProgDir\wolf3dport-game.ini"
            ; Back to the normal version
            Call RemovePlaced
            Call RestoreSteam
            ${If} $R8 != ""
                SetErrorLevel 9
                Return
            ${EndIf}
        ${EndIf}
        !insertmacro DropEntry "${NAME}"
        !insertmacro DropEntry "${SPEARNAME}"
        !insertmacro DropEntry "${STEAMNAME}"
        !insertmacro DropEntry "${STEAMSPEAR}"
        StrCpy $R8 "1"
    ${EndIf}

    SetOutPath $ProgDir

    ; Steam starts dosbox.exe for Spear of Destiny, so the program takes its place. Keep the first original.
    StrCpy $1 ""
    ${If} $Program == "dosbox.exe"
        StrCpy $0 "$ProgDir\dosbox.exe"
        Call IsPort                     ; somebody put it there by hand, then there is no original
    ${EndIf}
    ${If} $Program == "dosbox.exe"
    ${AndIf} $1 == ""
    ${AndIfNot} ${FileExists} "$ProgDir\dosbox-original.exe"
    ${AndIfNot} ${FileExists} "$INSTDIR\${BACKUP}"
        ClearErrors
        CopyFiles /SILENT "$ProgDir\dosbox.exe" "$ProgDir\dosbox-original.exe"
        ${If} ${Errors}
        ${OrIfNot} ${FileExists} "$ProgDir\dosbox-original.exe"
            ${If} $Mode == "place"
                Call UndoPlace
            ${EndIf}
            MessageBox MB_OK|MB_ICONSTOP "$(ConfigError)" /SD IDOK
            SetErrorLevel 4
            Return
        ${EndIf}
    ${EndIf}

    ; They could not be changed with a write protection
    ${If} $Mode != "own"
        ${If} ${FileExists} "$ProgDir\$Program"
            SetFileAttributes "$ProgDir\$Program" NORMAL
        ${EndIf}
        ${If} ${FileExists} "$ProgDir\launcher_settings.cfg"
            SetFileAttributes "$ProgDir\launcher_settings.cfg" NORMAL
        ${EndIf}
    ${EndIf}

    ; Asks again as long as the game is running
    retry:
    ClearErrors
    SetOverwrite try
    File "/oname=$Program" "${EXE}"
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        ${If} $Mode == "place"
            Call UndoPlace
        ${ElseIf} $Mode == "own"
            SetOutPath $TEMP
            RMDir /r "$INSTDIR\${NEWGAME}"
            RMDir "$INSTDIR"
        ${EndIf}
        SetErrorLevel 3
        Return
    ${EndIf}
    SetOverwrite on
    File "/oname=wolf3dport-license.txt" "..\license-gpl.txt"

    ${If} $Mode == "steam"
    ${OrIf} $Mode == "place"
        ${If} $Program != "dosbox.exe"
            ; Keep the first original, it can be in the backup already
            ${IfNot} ${FileExists} "$ProgDir\launcher_settings.cfg.bak"
            ${AndIfNot} ${FileExists} "$INSTDIR\${BACKUP}"
                CopyFiles /SILENT "$ProgDir\launcher_settings.cfg" "$ProgDir\launcher_settings.cfg.bak"
            ${EndIf}

            ; With the ZIP archive the launcher was replaced by hand
            StrCpy $0 "$ProgDir\Launcher.exe"
            Call IsPort
            ${If} $1 == "1"
                File "/oname=Launcher.exe" "${EXE}"
            ${EndIf}

            StrCpy $R0 "wolf3dport.exe"
            Call SetBinaryPath
            ${If} ${Errors}
                ${If} $Mode == "place"
                    Call UndoPlace
                ${ElseIf} $Updating != "1"
                    Delete "$ProgDir\wolf3dport.exe"
                    Delete "$ProgDir\wolf3dport-license.txt"
                ${EndIf}
                MessageBox MB_OK|MB_ICONSTOP "$(ConfigError)" /SD IDOK
                SetErrorLevel 4
                Return
            ${EndIf}
        ${EndIf}
    ${ElseIf} $Mode == "update"
        Call RenewShortcuts
        ${If} $FirstOwn == ""
            StrCpy $FirstOwn $INSTDIR
        ${EndIf}
    ${EndIf}

    ${If} $Mode == "own"
    ${OrIf} $Mode == "place"
        ; Only one release at a time
        ; Windows can hold new files for a moment, for example to scan them
        retrymove:
        StrCpy $1 0
        ${Do}
            RMDir /r "$ProgDir\game"
            ClearErrors
            Rename "$INSTDIR\${NEWGAME}" "$ProgDir\game"
            ${IfNot} ${Errors}
                ${ExitDo}
            ${EndIf}
            IntOp $1 $1 + 1
            Sleep 250
        ${LoopUntil} $1 > 40
        ${If} $1 > 40
            MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retrymove
            ${If} $Mode == "place"
                Call UndoPlace
            ${Else}
                SetOutPath $TEMP
                RMDir /r "$INSTDIR\${NEWGAME}"
            ${EndIf}
            SetErrorLevel 6
            Return
        ${EndIf}
        ${If} $Mode == "place"
            WriteINIStr "$ProgDir\wolf3dport-game.ini" "game" "name" "$GameName"
            ; Both are in the backup
            Delete "$ProgDir\dosbox-original.exe"
            Delete "$ProgDir\launcher_settings.cfg.bak"
            ${If} $Program == "dosbox.exe"
                ; Steam can put its own dosbox.exe back, but the uninstaller needs the program for the backup
                File "/oname=wolf3dport-restore.exe" "${EXE}"
            ${EndIf}
        ${Else}
            Call RemoveOldData
        ${EndIf}

        ; It has a folder of its own, so it is still there after an update without the disc
        StrCpy $0 $GameName 24
        ${If} $0 == "Wolfenstein 3D Macintosh"
        ${AndIf} $WithMusic == "1"
        ${AndIf} $Disc != ""
            ClearErrors
            ExecWait '"$ProgDir\$Program" --copymusic "$Disc" "$ProgDir\Music"' $0
            ${If} ${Errors}
            ${OrIf} $0 != 0
                StrCpy $MusicText "$(MusicError)$\r$\n$\r$\n"
            ${Else}
                StrCpy $MusicText "$(MusicDone)$\r$\n$\r$\n"
            ${EndIf}
        ${EndIf}

        ${If} $Mode == "own"
            ${If} $FirstOwn == ""
                StrCpy $FirstOwn $INSTDIR
            ${EndIf}
            Call RenewShortcuts             ; new ones are made on the last page
        ${EndIf}
        WriteRegStr HKCU "$UninstKey" "DataSource" "$Source"
    ${EndIf}

    ${If} $Import == "1"
    ${AndIf} $Updating != "1"
    ${AndIf} ${FileExists} "$Source\SAVEGAM?.$Kind"
        SetOutPath $Source
        ClearErrors
        ExecWait '"$ProgDir\$Program" --importsaves' $0
        SetOutPath $ProgDir
        ${If} ${Errors}
            StrCpy $0 256
        ${EndIf}
        ; Number of imported saves plus 256 times the number of failed ones
        IntOp $1 $0 & 255
        IntOp $2 $0 / 256
        IntOp $Imported $Imported + $1
        IntOp $NotImported $NotImported + $2
    ${EndIf}

    IntOp $GamesDone $GamesDone + 1
    Call RememberShortcut
    WriteUninstaller "$ProgDir\wolf3dport-uninstall.exe"
    WriteRegStr HKCU "$UninstKey" "DisplayName" "$GameName"
    WriteRegStr HKCU "$UninstKey" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "$UninstKey" "Publisher" "wierucha"
    WriteRegStr HKCU "$UninstKey" "DisplayIcon" "$ProgDir\$Program,$Icon"
    WriteRegStr HKCU "$UninstKey" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "$UninstKey" "UninstallString" '"$ProgDir\wolf3dport-uninstall.exe"'
    WriteRegStr HKCU "$UninstKey" "QuietUninstallString" '"$ProgDir\wolf3dport-uninstall.exe" /S'
    ${If} "$Mode$NewDest" == "own1"
        WriteRegStr HKCU "$UninstKey" "NewFolder" "1"
    ${EndIf}
    WriteRegDWORD HKCU "$UninstKey" "NoModify" 1
    WriteRegDWORD HKCU "$UninstKey" "NoRepair" 1
    StrCpy $R9 5300
    ${If} ${FileExists} "$ProgDir\Music\Song*"
        ${GetSize} "$ProgDir\Music" "/S=0K" $0 $1 $2
        IntOp $R9 $R9 + $0
    ${EndIf}
    ${If} ${FileExists} "$ProgDir\game\*.*"
        ${GetSize} "$ProgDir\game" "/S=0K" $0 $1 $2
        IntOp $R9 $R9 + $0
    ${EndIf}
    WriteRegDWORD HKCU "$UninstKey" "EstimatedSize" $R9
    StrCpy $R8 ""
FunctionEnd

; One of the games in installed.ini gets the new program, everything else stays
Function UpdateInstalled
    ReadINIStr $GameName "$PLUGINSDIR\installed.ini" "$ThisGame" "name"
    ReadINIStr $ProgDir "$PLUGINSDIR\installed.ini" "$ThisGame" "program"
    ReadINIStr $Target "$PLUGINSDIR\installed.ini" "$ThisGame" "folder"
    StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
    StrCpy $Program "wolf3dport.exe"
    StrCpy $Mode "update"
    StrCpy $Kind ""
    StrCpy $Source ""
    Call ChooseIcon
    ${If} $ProgDir != $Target
        StrCpy $Mode "steam"
        ${GetFileName} "$ProgDir" $0
        ${If} $0 == "base"
            StrCpy $Program "dosbox.exe"
        ${EndIf}
    ${EndIf}
    Call InstallGame
    ${If} $R8 == ""
        StrCpy $R7 "$R7$GameName$\r$\n"
        IntOp $NewIcons $NewIcons + 1
        ${If} $Mode == "steam"
        ${AndIf} $SteamStart == ""
            StrCpy $SteamStart ${APPID}
            ${If} $Program == "dosbox.exe"
                StrCpy $SteamStart ${SPEARAPPID}
            ${EndIf}
        ${EndIf}
    ${EndIf}
FunctionEnd

; One of the games in the list
Function InstallFound
    StrCpy $Mode "own"
    ReadINIStr $GameName "$PLUGINSDIR\games.ini" "$ThisGame" "title"
    ReadINIStr $Kind "$PLUGINSDIR\games.ini" "$ThisGame" "kind"
    ReadINIStr $Source "$PLUGINSDIR\games.ini" "$ThisGame" "source"
    Call ChooseIcon
    StrCpy $GameName "$GameName Classic Redux"
    ; Until version 1.2.6 these had the folder of the full version, and the saved games are there.
    ${If} $GameName == "Wolfenstein 3D Shareware Classic Redux"
    ${OrIf} $GameName == "Wolfenstein 3D Three Episodes Classic Redux"
        ReadRegStr $0 HKCU "${UNINSTKEYS}\${NAME}" "InstallLocation"
        ${If} ${FileExists} "$0\VSWAP.$Kind"
            StrCpy $GameName "${NAME}"
        ${EndIf}
    ${EndIf}
    ; The one in Steam has this name, but a game that is there already keeps it
    ${If} $GameName == "${NAME}"
    ${OrIf} $GameName == "${SPEARNAME}"
        ReadRegStr $0 HKCU "${UNINSTKEYS}\$GameName" "InstallLocation"
        ${If} $0 != ""
        ${AndIf} ${FileExists} "$0\wolf3dport-uninstall.exe"
        ${ElseIf} $GameName == "${NAME}"
            ${If} $WMode == "steam"
            ${OrIf} ${FileExists} "$0\DOSBox\wolf3dport-uninstall.exe"
                StrCpy $GameName "Wolfenstein 3D Without Steam Classic Redux"
            ${EndIf}
        ${Else}
            ${If} $SMode == "steam"
            ${OrIf} ${FileExists} "$0\base\wolf3dport-uninstall.exe"
                StrCpy $GameName "Spear of Destiny Without Steam Classic Redux"
            ${EndIf}
        ${EndIf}
    ${EndIf}
    StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
    StrCpy $Program "wolf3dport.exe"
    StrCpy $Target "$DestDir\$GameName"
    StrCpy $ProgDir $Target
    Call InstallGame
    ${If} $R8 == ""
        StrCpy $R7 "$R7$GameName$\r$\n"
        IntOp $NewIcons $NewIcons + 1
    ${EndIf}
FunctionEnd

; The normal version in Steam has the usual name, except if a game without Steam has it already
!macro NameInSteam TITLE OTHER
    StrCpy $GameName "${TITLE}"
    ReadRegStr $0 HKCU "${UNINSTKEYS}\${TITLE}" "InstallLocation"
    ${If} $0 != ""
    ${AndIf} $0 != $Target
    ${AndIf} ${FileExists} "$0\wolf3dport-uninstall.exe"
        StrCpy $GameName "${OTHER}"
    ${EndIf}
    StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
!macroend

; One of the games in the list takes the place of the one in Steam, in the folder $Target
!macro InstallPlace WHICH FOLDER PROGRAM ID
    ${If} $${WHICH}Pick != ""
        StrCpy $ThisGame $${WHICH}Pick
        StrCpy $Mode "place"
        ReadINIStr $GameName "$PLUGINSDIR\games.ini" "$ThisGame" "title"
        ReadINIStr $Kind "$PLUGINSDIR\games.ini" "$ThisGame" "kind"
        ReadINIStr $Source "$PLUGINSDIR\games.ini" "$ThisGame" "source"
        Call ChooseIcon
        StrCpy $GameName "$GameName in Steam Classic Redux"
        ; The same version can be in both places
        ReadRegStr $0 HKCU "${UNINSTKEYS}\$GameName" "InstallLocation"
        ${If} $0 != ""
        ${AndIf} $0 != $${WHICH}Steam
            StrCpy $GameName $GameName -14
            StrCpy $GameName "$GameName 2 Classic Redux"
        ${EndIf}
        ; It keeps the number, the saved games are in a folder with this name
        ReadINIStr $0 "$${WHICH}Steam\${FOLDER}\wolf3dport-game.ini" "game" "name"
        StrCpy $1 $GameName -14
        ${If} $0 == "$1 2 Classic Redux"
            StrCpy $GameName $0
        ${EndIf}
        StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
        StrCpy $Program "${PROGRAM}"
        StrCpy $Target $${WHICH}Steam
        StrCpy $ProgDir "$Target\${FOLDER}"
        Call InstallGame
        ${If} $R8 == ""
            StrCpy $R6 "1"
            ${If} $SteamStart == ""
                StrCpy $SteamStart ${ID}
            ${EndIf}
        ${EndIf}
    ${EndIf}
!macroend

Section
    StrCpy $NewIcons 0
    StrCpy $FirstOwn ""
    StrCpy $Imported 0
    StrCpy $NotImported 0
    StrCpy $ImportText ""
    StrCpy $MusicText ""
    StrCpy $DoneText ""
    StrCpy $R6 ""                       ; something for Steam
    StrCpy $R7 ""                       ; names of the desktop icons

    StrCpy $SteamStart ""
    StrCpy $GamesDone 0
    StrCpy $LinkCount 0
    !insertmacro NewIni "$PLUGINSDIR\shortcuts.ini"

    ${If} $Updating == "1"
        IntOp $LastGame $InstCount - 1
        ${ForEach} $ThisGame 0 $LastGame + 1
            Call UpdateInstalled
        ${Next}
        ${If} $R7 == ""
            Quit
        ${EndIf}
        ${If} $NewIcons > 4
            StrCpy $R7 "$NewIcons games$\r$\n"
        ${EndIf}
        StrCpy $0 "$(DoneAsBefore)"
        ${If} $GamesDone > 1
            StrCpy $0 "$(DoneAsBeforeMany)"
        ${EndIf}
        StrCpy $DoneText "$(DoneUpdate)$\r$\n$R7$\r$\n$0$\r$\n$\r$\n$(DoneUndo)"
        Return
    ${EndIf}

    Call HasOldSaves
    StrCpy $R5 $R9
    ${IfNot} ${FileExists} "$DestDir\*.*"
        StrCpy $NewDest "1"
    ${EndIf}

    ; The normal versions stay out of the way then
    ${If} $WPick != ""
        StrCpy $WDo ""
    ${EndIf}
    ${If} $SPick != ""
    ${AndIf} $SMode == "steam"
        StrCpy $SDo ""
    ${EndIf}
    ; The first mission from the folder of Wolfenstein 3D would have the same place as the one that the player has chosen
    ${If} $SDo == "1"
    ${AndIf} $SMode == "own"
    ${AndIf} $Folder == "1"
    ${AndIf} $Count > 0
        IntOp $LastGame $Count - 1
        ${ForEach} $ThisGame 0 $LastGame + 1
            ReadINIStr $0 "$PLUGINSDIR\games.ini" "$ThisGame" "do"
            ReadINIStr $1 "$PLUGINSDIR\games.ini" "$ThisGame" "title"
            ${If} "$0$1" == "1Spear of Destiny"
            ${AndIf} $WPick != $ThisGame
                StrCpy $SDo ""
            ${EndIf}
        ${Next}
    ${EndIf}

    ${If} $WDo == "1"
        StrCpy $Mode $WMode
        StrCpy $Source $WSource
        StrCpy $Kind "wl6"
        StrCpy $Icon 0
        StrCpy $Program "wolf3dport.exe"
        StrCpy $Target $WSteam
        StrCpy $ProgDir "$WSteam\DOSBox"
        !insertmacro NameInSteam "${NAME}" "${STEAMNAME}"
        Call InstallGame
        ${If} $R8 != ""
            StrCpy $WDo ""
        ${Else}
            StrCpy $R6 "1"
            StrCpy $SteamStart ${APPID}
        ${EndIf}
    ${EndIf}

    ${If} $SDo == "1"
        StrCpy $Mode $SMode
        StrCpy $Source $SSource
        StrCpy $Kind "sod"
        StrCpy $GameName "${SPEARNAME}"
        StrCpy $UninstKey "${UNINSTKEYS}\${SPEARNAME}"
        StrCpy $Icon 1
        ${If} $Mode == "steam"
            StrCpy $Program "dosbox.exe"
            StrCpy $Target $SSteam
            StrCpy $ProgDir "$SSteam\base"
            !insertmacro NameInSteam "${SPEARNAME}" "${STEAMSPEAR}"
        ${Else}
            StrCpy $Program "wolf3dport.exe"
            StrCpy $Target "$DestDir\${SPEARNAME}"
            StrCpy $ProgDir $Target
        ${EndIf}
        Call InstallGame
        ${If} $R8 != ""
            StrCpy $SDo ""
        ${ElseIf} $Mode == "steam"
            StrCpy $R6 "1"
            ${If} $SteamStart == ""
                StrCpy $SteamStart ${SPEARAPPID}
            ${EndIf}
        ${Else}
            StrCpy $R7 "$R7$GameName$\r$\n"
            IntOp $NewIcons $NewIcons + 1
        ${EndIf}
    ${EndIf}

    ${If} $Folder == "1"
    ${AndIf} $Count > 0
        IntOp $LastGame $Count - 1
        ${ForEach} $ThisGame 0 $LastGame + 1
            ReadINIStr $0 "$PLUGINSDIR\games.ini" "$ThisGame" "do"
            ${If} $0 == "1"
            ${AndIf} $WPick != $ThisGame
            ${AndIf} $SPick != $ThisGame
                Call InstallFound
            ${EndIf}
        ${Next}
    ${EndIf}

    ; Last, because the other games can come from a folder that is packed now
    !insertmacro InstallPlace W "DOSBox" "wolf3dport.exe" ${APPID}
    !insertmacro InstallPlace S "base" "dosbox.exe" ${SPEARAPPID}

    ${If} "$WDo$SDo$R6$R7" == ""
        Quit
    ${EndIf}

    ; Without windows there is no last page
    ${If} ${Silent}
        StrCpy $LinkDesk "1"
        StrCpy $LinkStart "1"
        Call CreateLinks
    ${EndIf}

    ${If} $R6 != ""
        StrCpy $DoneText "$(DoneSteam)"
    ${EndIf}
    ${If} $NewIcons > 3
        StrCpy $DoneText "$DoneText$(DoneMany)$\r$\n$\r$\n"
    ${ElseIf} $NewIcons > 0
        StrCpy $DoneText "$DoneText$(DoneOwn)$\r$\n$R7$\r$\n"
    ${EndIf}
    StrCpy $DoneText "$DoneText$(DoneUndo)"

    ${If} $Import == "1"
    ${AndIf} $R5 != ""
        ${If} $Imported == 0
        ${AndIf} $NotImported == 0
            StrCpy $ImportText "Your old saved games have already been imported."
        ${ElseIf} $NotImported == 0
            StrCpy $ImportText "Saved games imported: $Imported"
        ${Else}
            StrCpy $ImportText "Saved games imported: $Imported; couldn't import: $NotImported"
        ${EndIf}
        StrCpy $ImportText "$ImportText$\r$\n$\r$\n"
    ${EndIf}
SectionEnd

; ---------------------------------------------------------------------------
; Removing the games. The uninstaller of every game can also remove the other ones.

; Finds out about the game in the folder $ProgDir. The program is in the DOSBox folder for Wolfenstein 3D in Steam and in
; the base folder for Spear of Destiny.
!macro NameOfSteam TITLE OTHER
    ${GetParent} "$ProgDir" $INSTDIR
    StrCpy $GameName "${TITLE}"
    ReadRegStr $0 HKCU "${UNINSTKEYS}\${OTHER}" "InstallLocation"
    ${If} $0 == $INSTDIR
        StrCpy $GameName "${OTHER}"
    ${EndIf}
    ReadINIStr $0 "$ProgDir\wolf3dport-game.ini" "game" "name"
    ${If} $0 != ""
        StrCpy $GameName $0
    ${EndIf}
!macroend
Function un.Identify
    StrCpy $INSTDIR $ProgDir
    StrCpy $Mode "own"
    StrCpy $Program "wolf3dport.exe"
    StrCpy $Gone ""
    ${GetFileName} "$ProgDir" $GameName     ; the folder has the name of the game
    ${If} $GameName == "DOSBox"
        StrCpy $Mode "steam"
        !insertmacro NameOfSteam "${NAME}" "${STEAMNAME}"
        ${IfNot} ${FileExists} "$ProgDir\Launcher.exe"
            StrCpy $Gone "1"
        ${EndIf}
    ${ElseIf} $GameName == "base"
        StrCpy $Mode "steam"
        StrCpy $Program "dosbox.exe"
        !insertmacro NameOfSteam "${SPEARNAME}" "${STEAMSPEAR}"
        ${IfNot} ${FileExists} "$ProgDir\dosbox.exe"
            StrCpy $Gone "1"
        ${EndIf}
    ${EndIf}
    StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
FunctionEnd

; All installed games go to installed.ini, the one of this uninstaller is number $ThisGame
Function un.onInit
    SetRegView 64
    InitPluginsDir
    StrCpy $FirstOwn $INSTDIR           ; $INSTDIR changes with every game
    StrCpy $ProgDir $INSTDIR
    Call un.Identify
    !insertmacro NewIni "$PLUGINSDIR\installed.ini"
    StrCpy $InstCount 0
    StrCpy $ThisGame ""
    StrCpy $Import ""                   ; 1 = delete the saved games too, 0 = keep them, empty = ask
    StrCpy $9 0
    next:
        ClearErrors
        EnumRegKey $R0 HKCU "${UNINSTKEYS}" $9
        ${If} $R0 != ""
            IntOp $9 $9 + 1
            StrCpy $R4 $R0 14 -14
            ReadRegStr $R5 HKCU "${UNINSTKEYS}\$R0" "Publisher"
            ${If} $R4 == " Classic Redux"
            ${AndIf} $R5 == "wierucha"
                ReadRegStr $R2 HKCU "${UNINSTKEYS}\$R0" "UninstallString"
                StrCpy $R2 $R2 -26 1        ; "folder\wolf3dport-uninstall.exe"
                ${If} ${FileExists} "$R2\wolf3dport-uninstall.exe"
                    ${If} $R0 == $GameName
                        StrCpy $ThisGame $InstCount
                    ${EndIf}
                    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "name" "$R0"
                    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "program" "$R2"
                    WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "do" "0"
                    IntOp $InstCount $InstCount + 1
                ${EndIf}
            ${EndIf}
            Goto next
        ${EndIf}
    ${If} $ThisGame == ""                   ; without an entry in the Windows settings
        StrCpy $ThisGame $InstCount
        WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "name" "$GameName"
        WriteINIStr "$PLUGINSDIR\installed.ini" "$InstCount" "program" "$ProgDir"
        IntOp $InstCount $InstCount + 1
    ${EndIf}
    WriteINIStr "$PLUGINSDIR\installed.ini" "$ThisGame" "do" "1"

    ; For tests: /ALL and /DELETESAVES
    ${un.GetParameters} $0
    ClearErrors
    ${un.GetOptions} $0 "/ALL" $1
    ${IfNot} ${Errors}
        IntOp $4 $InstCount - 1
        ${ForEach} $5 0 $4 + 1
            WriteINIStr "$PLUGINSDIR\installed.ini" "$5" "do" "1"
        ${Next}
    ${EndIf}
    ClearErrors
    ${un.GetOptions} $0 "/DELETESAVES" $1
    ${IfNot} ${Errors}
        StrCpy $Import "1"
    ${EndIf}
FunctionEnd

; It is the first page then, there is nothing to go back to
Function un.ConfirmShow
    GetDlgItem $0 $HWNDPARENT 3
    ShowWindow $0 ${SW_HIDE}
FunctionEnd
Function un.ConfirmPre
    ${If} $InstCount > 1
        Abort
    ${EndIf}
FunctionEnd

Function un.ListShow
    ${If} $InstCount < 2
        Abort
    ${EndIf}
    !insertmacro MUI_HEADER_TEXT "$(ListTitle)" "$(ListSubtitle)"
    nsDialogs::Create 1018
    Pop $0
    ; A list with boxes: report, one selection, no header
    nsDialogs::CreateControl "SysListView32" ${WS_VISIBLE}|${WS_CHILD}|${WS_TABSTOP}|0x4005 ${WS_EX_CLIENTEDGE} 0 0 100% 118u ""
    Pop $List
    SendMessage $List ${LVM_SETEXTENDEDLISTVIEWSTYLE} 0x24 0x24
    System::Call '*(i 2, i 0, i 600, i 0, p 0, i 0, i 0, i 0, i 0, i 0, i 0, i 0, i 0)p.r3'
    SendMessage $List ${LVM_INSERTCOLUMNW} 0 $3
    System::Free $3
    IntOp $4 $InstCount - 1
    ${ForEach} $5 0 $4 + 1
        ReadINIStr $6 "$PLUGINSDIR\installed.ini" "$5" "name"
        StrCpy $6 $6 -14                    ; without Classic Redux
        System::Call '*(&w1024 "$6")p.r7'
        System::Call '*(i 1, i r5, i 0, i 0, i 0, i 0, p r7, i 0, i 0, p 0, i 0, i 0, i 0, i 0, p 0, p 0, i 0, i 0)p.r3'
        SendMessage $List ${LVM_INSERTITEMW} 0 $3
        System::Free $3
        System::Free $7
        ReadINIStr $6 "$PLUGINSDIR\installed.ini" "$5" "do"
        ${If} $6 == "1"
            StrCpy $6 "0x2000"
        ${Else}
            StrCpy $6 "0x1000"
        ${EndIf}
        System::Call '*(i 0, i 0, i 0, i $6, i 0xF000, i 0, p 0, i 0, i 0, p 0, i 0, i 0, i 0, i 0, p 0, p 0, i 0, i 0)p.r3'
        SendMessage $List ${LVM_SETITEMSTATE} $5 $3
        System::Free $3
    ${Next}
    SendMessage $List ${LVM_SETCOLUMNWIDTH} 0 -1
    ${NSD_CreateCheckbox} 0 125u 100% 12u "$(ListSaves)"
    Pop $ImportBox
    ${If} $Import == "1"
        ${NSD_Check} $ImportBox
    ${EndIf}
    GetDlgItem $0 $HWNDPARENT 1
    SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^UninstallBtn)"
    Call un.WatchInstalled
    ${NSD_CreateTimer} un.WatchInstalled 150
    nsDialogs::Show
FunctionEnd

Function un.ListLeave
    StrCpy $1 ""
    IntOp $4 $InstCount - 1
    ${ForEach} $5 0 $4 + 1
        SendMessage $List ${LVM_GETITEMSTATE} $5 0xF000 $6
        IntOp $6 $6 >> 13
        WriteINIStr "$PLUGINSDIR\installed.ini" "$5" "do" "$6"
        ${If} $6 == 1
            StrCpy $1 "1"
        ${EndIf}
    ${Next}
    ${If} $1 == ""
        MessageBox MB_OK|MB_ICONINFORMATION "$(GamesNone)"
        Abort
    ${EndIf}
    ${NSD_GetState} $ImportBox $0
    StrCpy $Import "0"
    ${If} $0 == ${BST_CHECKED}
        StrCpy $Import "1"
    ${EndIf}
FunctionEnd

; Our own files in the folder $R0
Function un.DeleteSaves
    Delete "$R0\savegam?.wl?"
    Delete "$R0\savegam?.s*"
    Delete "$R0\savegam?.r*"
    Delete "$R0\savegam?.mac"
    Delete "$R0\savegam.tmp"
    Delete "$R0\config.*"
    Delete "$R0\imported.txt"
    RMDir "$R0"
FunctionEnd

; All saved games and settings in $ProgDir
Function un.DeleteAllSaves
    Delete "$ProgDir\wolf3d.ini"
    Delete "$ProgDir\WSHOT???.BMP"
    StrCpy $R0 "$ProgDir\saves"
    Call un.DeleteSaves
    ; Other versions that were in the place in Steam before
    FindFirst $R2 $R3 "$ProgDir\saves of *"
    ${DoWhile} $R3 != ""
        StrCpy $R0 "$ProgDir\$R3"
        Call un.DeleteSaves
        FindNext $R2 $R3
    ${Loop}
    FindClose $R2
FunctionEnd

; Removes the game in $ProgDir. $R8 is not empty if it did not work.
Function un.RemoveGame
    StrCpy $R8 "1"
    Call un.Identify

    ; The game would not start any more if only the program was gone
    ${If} "$Mode$Gone" == "steam"
    ${AndIf} $Program != "dosbox.exe"
        StrCpy $R0 "dosbox.exe"
        Call un.SetBinaryPath
        ${If} ${Errors}
            MessageBox MB_OK|MB_ICONSTOP "$(Running)" /SD IDOK
            Return
        ${EndIf}
    ${EndIf}

    ; It restores the files of the Steam version later
    StrCpy $0 "$ProgDir\$Program"
    ${If} ${FileExists} "$ProgDir\wolf3dport-restore.exe"
        StrCpy $0 "$ProgDir\wolf3dport-restore.exe"
    ${EndIf}
    Delete "$PLUGINSDIR\finder.exe"
    CopyFiles /SILENT "$0" "$PLUGINSDIR\finder.exe"

    ; Steam has put its own program back
    StrCpy $1 "1"
    ${If} "$Program$Gone" == "dosbox.exe"
        StrCpy $0 "$ProgDir\dosbox.exe"
        Call un.IsPort
    ${EndIf}
    ${If} $1 == ""
        Delete "$ProgDir\dosbox-original.exe"
    ${EndIf}
    StrCpy $R9 $1
    retry:
    ClearErrors
    ${If} $R9 == "1"
        Delete "$ProgDir\$Program"
    ${EndIf}
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        ${If} $Mode == "steam"
        ${AndIf} $Program != "dosbox.exe"
            StrCpy $R0 "wolf3dport.exe"
            Call un.SetBinaryPath
        ${EndIf}
        Return
    ${EndIf}

    StrCpy $R7 $Import
    ${If} $R7 == ""
        StrCpy $R7 "0"
        MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "$(RemoveSaves)" /SD IDNO IDNO keep
        StrCpy $R7 "1"
        keep:
    ${EndIf}
    ${If} $R7 == "1"
        Call un.DeleteAllSaves
    ${EndIf}

    ${If} $Mode == "steam"
        ${If} $Gone == "1"
            Delete "$ProgDir\dosbox-original.exe"
        ${ElseIf} $Program == "dosbox.exe"
        ${AndIf} ${FileExists} "$ProgDir\dosbox-original.exe"
            Rename "$ProgDir\dosbox-original.exe" "$ProgDir\dosbox.exe"
        ${EndIf}
        Delete "$ProgDir\wolf3dport-license.txt"
        Delete "$ProgDir\launcher_settings.cfg.bak"
        Delete "$DESKTOP\$GameName.url"
        Delete "$SMPROGRAMS\$GameName.url"
        Call un.RemovePlaced
        ${If} $Gone == "1"
            ; Nobody needs the files any more, but saved games can be in the backup
            ${If} $R7 == "1"
                Delete "$INSTDIR\${BACKUP}"
                Delete "$INSTDIR\${OLDBACKUP}"
            ${EndIf}
        ${Else}
            Call un.RestoreSteam
            ; The program can still be ours if it was replaced by hand, without a copy of the original
            StrCpy $0 "$ProgDir\dosbox.exe"
            ${If} $Program != "dosbox.exe"
                StrCpy $0 "$ProgDir\Launcher.exe"
            ${EndIf}
            StrCpy $R6 $0
            Call un.IsPort
            ${If} $1 == "1"
            ${OrIfNot} ${FileExists} "$R6"
                Delete "$R6"
                ${If} $R8 == ""
                    MessageBox MB_OK|MB_ICONINFORMATION "$(VerifyNote)" /SD IDOK
                ${EndIf}
            ${EndIf}
        ${EndIf}
        ${If} $R7 == "1"
            Delete "$INSTDIR\${OLDBACKUP}"
            Call un.DeleteAllSaves          ; the ones of the normal version were in the backup
        ${EndIf}
    ${Else}
        Call un.RemoveOwn
    ${EndIf}

    Delete "$ProgDir\wolf3dport-uninstall.exe"
    ${If} $Gone == "1"
        SetOutPath $TEMP
        RMDir $ProgDir                      ; all of them only if they are empty
        RMDir "$INSTDIR\base"
        RMDir $INSTDIR
    ${EndIf}
    ${If} $Mode == "own"
        ; Stays if there are still saves in it
        SetOutPath $TEMP
        RMDir "$INSTDIR\saves"
        RMDir $INSTDIR
        ReadRegStr $0 HKCU "$UninstKey" "NewFolder"
        ${If} $0 == "1"
            ${If} $NewDest != ""
                RMDir "$NewDest"
            ${EndIf}
            ${GetParent} "$INSTDIR" $NewDest
        ${EndIf}
    ${EndIf}
    DeleteRegKey HKCU "$UninstKey"
    StrCpy $R8 ""
FunctionEnd

Section Uninstall
    StrCpy $GamesDone 0
    IntOp $LastGame $InstCount - 1
    ${ForEach} $ThisGame 0 $LastGame + 1
        ReadINIStr $0 "$PLUGINSDIR\installed.ini" "$ThisGame" "do"
        ${If} $0 == "1"
            ReadINIStr $ProgDir "$PLUGINSDIR\installed.ini" "$ThisGame" "program"
            Call un.RemoveGame
            ${If} $R8 == ""
                IntOp $GamesDone $GamesDone + 1
            ${EndIf}
        ${EndIf}
    ${Next}
    ${If} $GamesDone == 0
        SetErrorLevel 3
        Abort
    ${EndIf}
    ; The folder for the games, only if nothing else is in it
    ${If} $NewDest != ""
        RMDir "$NewDest"
    ${EndIf}
SectionEnd
