; Installer for Wolfenstein 3D Classic Redux. Finds Wolfenstein 3D and Spear of Destiny in the Steam
; libraries by itself. Otherwise the player chooses the folder of any other release, its data files are
; copied then. Each game has its own copy of the program and its own entry in the Windows settings.
; Build: makensis -DVERSION=1.2.5 -DEXE=path\wolf3dport.exe -DOUT=Wolfenstein-3D-Classic-Redux-Setup.exe installer.nsi

Unicode true
Target amd64-unicode
SetCompressor /SOLID lzma

!include MUI2.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!include WordFunc.nsh
!include nsDialogs.nsh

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
BrandingText "${NAME} by wierucha"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=0 ProductName "${NAME}"
VIAddVersionKey /LANG=0 ProductVersion "${VERSION}"
VIAddVersionKey /LANG=0 FileVersion "${VERSION}"
VIAddVersionKey /LANG=0 FileDescription "${NAME} Setup"
VIAddVersionKey /LANG=0 LegalCopyright "Copyright (C) 2026 wierucha. Based on Intenseflow, Wolf4SDL and the source by id Software. GPL-2.0"
VIAddVersionKey /LANG=0 CompanyName "wierucha"

; Both games, W = Wolfenstein 3D, S = Spear of Destiny. The mode is steam or own, empty if there is none.
Var WMode
Var WSource        ; folder with the data files
Var WExt           ; and their extension
Var WSteam         ; folder of the Steam version
Var WDo            ; 1 = install it
Var SMode
Var SSource
Var SExt
Var SSteam
Var SDo
; The same for the folder that the player chose
Var FWMode
Var FWSource
Var FWExt
Var FWSteam
Var FSMode
Var FSSource
Var FSExt
Var FSSteam

; The game that is installed right now
Var Mode
Var Source
Var Ext
Var Target         ; becomes $INSTDIR
Var ProgDir        ; folder of the program
Var Program        ; and its name
Var GameName
Var UninstKey
Var Icon

Var Choice         ; the folder the player chose
Var Folder         ; 1 = ask for a folder
Var WBox
Var SBox
Var FolderBox
Var WelcomeText
Var DoneText
Var ImportBox
Var Import         ; 1 = import the old saves
Var ImportText     ; what became of them
Var Imported
Var NotImported

!define MUI_ICON "..\dist\wolf3dport.ico"
!define MUI_UNICON "..\dist\wolf3dport.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "$(WelcomeTitle)"
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!insertmacro MUI_PAGE_WELCOME

; Only shown if something was found
Page custom GamesShow GamesLeave

; Only shown if nothing was found or the player wants it
!define MUI_PAGE_CUSTOMFUNCTION_PRE FolderPre
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE UseChoice
!define MUI_PAGE_HEADER_TEXT "$(FolderTitle)"
!define MUI_PAGE_HEADER_SUBTEXT "$(FolderSubtitle)"
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(FolderText)"
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Folder with the game"
!insertmacro MUI_PAGE_DIRECTORY

; Only shown if there are saved games of the DOS version
Page custom ImportShow ImportLeave

!insertmacro MUI_PAGE_INSTFILES

!define MUI_FINISHPAGE_TEXT_LARGE
!define MUI_FINISHPAGE_TITLE "$(DoneTitle)"
!define MUI_FINISHPAGE_TEXT "$ImportText$DoneText"
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "$(PlayNow)"
!define MUI_FINISHPAGE_RUN_FUNCTION StartGame
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

LangString WelcomeTitle ${LANG_ENGLISH} "A better Wolfenstein 3D"
LangString WelcomeSteam ${LANG_ENGLISH} "This makes your Steam copies of Wolfenstein 3D and Spear of Destiny work better on modern computers, with support for Xbox and PlayStation controllers.$\r$\n$\r$\nYou keep starting the games in Steam as always. Nothing of the original games is lost, and you can undo this at any time.$\r$\n$\r$\nPlease close the games first if they are running."
LangString WelcomeOwn ${LANG_ENGLISH} "This makes Wolfenstein 3D and Spear of Destiny work better on modern computers, with support for Xbox and PlayStation controllers.$\r$\n$\r$\nThe Steam versions were not found on this computer. You can use any other copy: just choose its folder in the next step.$\r$\n$\r$\nIf you have a game in Steam, close this window, install it there and start this setup again."
LangString GamesTitle ${LANG_ENGLISH} "Which games?"
LangString GamesSubtitle ${LANG_ENGLISH} "These were found on your computer."
LangString GamesSteam ${LANG_ENGLISH} "You start it with Play in Steam."
LangString GamesOwn ${LANG_ENGLISH} "It gets an icon on your desktop."
LangString GamesMissing ${LANG_ENGLISH} "It was not found in Steam."
LangString GamesFolder ${LANG_ENGLISH} "Another copy of one of the games, I choose its folder"
LangString GamesNone ${LANG_ENGLISH} "Choose at least one game."
LangString FolderTitle ${LANG_ENGLISH} "Where is your game?"
LangString FolderSubtitle ${LANG_ENGLISH} "Choose the folder or the disc with the game."
LangString FolderText ${LANG_ENGLISH} "Click Browse and choose the folder where Wolfenstein 3D or Spear of Destiny is installed. It has files like VSWAP.WL6, VSWAP.WL1 or VSWAP.SOD.$\r$\n$\r$\nYou can click Next as soon as a game is found there. Your folder is not changed: the files that are needed are copied."
LangString DoneTitle ${LANG_ENGLISH} "All done!"
LangString DoneSteam ${LANG_ENGLISH} "From now on just click Play in Steam. If the old version ever comes back, run this setup again.$\r$\n$\r$\n"
LangString DoneOwn ${LANG_ENGLISH} "Start it with the new icon on your desktop or in the Start menu:"
LangString DoneUndo ${LANG_ENGLISH} "To undo this, uninstall it in Windows Settings, Apps."
LangString ImportTitle ${LANG_ENGLISH} "Your saved games"
LangString ImportSubtitle ${LANG_ENGLISH} "Continue where you left off in the old version."
LangString ImportInfo ${LANG_ENGLISH} "Saved games of the old DOS version were found. They can be copied to the new version, so that you can continue them.$\r$\n$\r$\nThe old files are not changed, and games you saved in the new version are not overwritten."
LangString ImportCheck ${LANG_ENGLISH} "Import my old saved games"
LangString PlayNow ${LANG_ENGLISH} "Play now"
LangString Running ${LANG_ENGLISH} "The game is still running, or its folder cannot be changed. Close the game and click Retry."
LangString ConfigError ${LANG_ENGLISH} "The files of the Steam version could not be changed. $GameName was not installed."
LangString WrongVersion ${LANG_ENGLISH} "This version of the game is not known or was modified, so it cannot be used. $GameName was not installed.$\r$\n$\r$\nSpear of Destiny and its mission packs, the full versions 1.1 to 1.4, the shareware versions 1.0 to 1.4, the prototypes from 1992 and the one of Rise of the Triad work."
LangString CopyError ${LANG_ENGLISH} "The files of the game could not be copied. $GameName was not installed."
LangString RemoveSaves ${LANG_ENGLISH} "Do you also want to delete your saved games and settings of $GameName?"

; ---------------------------------------------------------------------------
; Finding the games

!macro CheckSteam WHICH DIR
    ${If} "${WHICH}" == "W"
        ${If} ${FileExists} "${DIR}\DOSBox\Launcher.exe"
        ${AndIf} ${FileExists} "${DIR}\DOSBox\launcher_settings.cfg"
        ${AndIf} ${FileExists} "${DIR}\base\VSWAP.WL6"
            StrCpy $R1 "1"
        ${EndIf}
    ${Else}
        ${If} ${FileExists} "${DIR}\base\M1-SOD.EXE"
        ${AndIf} ${FileExists} "${DIR}\base\dosbox.exe"
        ${AndIf} ${FileExists} "${DIR}\base\VSWAP.SOD"
            StrCpy $R1 "1"
        ${EndIf}
    ${EndIf}
!macroend

; Sets the variables PRE.Mode and so on if the Steam version is in DIR
!macro TrySteamDir PRE WHICH DIR
    ${If} $${PRE}Mode == ""
        StrCpy $R1 ""
        !insertmacro CheckSteam "${WHICH}" "${DIR}"
        ${If} $R1 == "1"
            StrCpy $${PRE}Mode "steam"
            StrCpy $${PRE}Steam "${DIR}"
            StrCpy $${PRE}Source "${DIR}\base"
            ${If} "${WHICH}" == "W"
                StrCpy $${PRE}Ext "WL6"
            ${Else}
                StrCpy $${PRE}Ext "SOD"
            ${EndIf}
        ${EndIf}
    ${EndIf}
!macroend

; The same for the data files of any release
!macro TryData PRE DIR EXT
    ${If} $${PRE}Mode == ""
    ${AndIf} ${FileExists} "${DIR}\VSWAP.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\MAPHEAD.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\VGAHEAD.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\VGAGRAPH.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\VGADICT.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\AUDIOHED.${EXT}"
    ${AndIf} ${FileExists} "${DIR}\AUDIOT.${EXT}"
        ; Shareware 1.0 has its maps in MAPTEMP
        ${If} ${FileExists} "${DIR}\GAMEMAPS.${EXT}"
        ${OrIf} ${FileExists} "${DIR}\MAPTEMP.${EXT}"
            StrCpy $${PRE}Mode "own"
            StrCpy $${PRE}Source "${DIR}"
            StrCpy $${PRE}Ext "${EXT}"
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

; Looks into the libraries of the Steam folder in $1
Function TrySteam
    ${If} $1 == ""
        Return
    ${EndIf}
    ${WordReplace} $1 "/" "\" "+" $1
    StrCpy $0 $1
    Call TryLibrary

    ; Every other drive is listed as:  "path"  "D:\\SteamLibrary"
    ClearErrors
    FileOpen $2 "$1\steamapps\libraryfolders.vdf" r
    IfErrors done
    next:
        ClearErrors
        FileRead $2 $3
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

; Looks at $INSTDIR, for the variables that start with F. Both games can be there.
Function LookAtFolder
    StrCpy $FWMode ""
    StrCpy $FSMode ""
    ${If} $INSTDIR == ""
        Return
    ${EndIf}
    ; The folder of the Steam version, or DOSBox or base in it
    ${GetParent} "$INSTDIR" $R2
    !insertmacro TrySteamDir FW W "$INSTDIR"
    !insertmacro TrySteamDir FW W "$R2"
    !insertmacro TrySteamDir FS S "$INSTDIR"
    !insertmacro TrySteamDir FS S "$R2"
    !insertmacro TryData FW "$INSTDIR" "WL6"
    !insertmacro TryData FW "$INSTDIR\base" "WL6"
    !insertmacro TryData FW "$INSTDIR\WOLF3D" "WL6"
    !insertmacro TryData FW "$INSTDIR" "WL3"
    !insertmacro TryData FW "$INSTDIR\WOLF3D" "WL3"
    !insertmacro TryData FW "$INSTDIR" "WL1"
    !insertmacro TryData FW "$INSTDIR\WOLF3D" "WL1"
    !insertmacro TryData FS "$INSTDIR" "SOD"
    !insertmacro TryData FS "$INSTDIR\base" "SOD"
    !insertmacro TryData FS "$INSTDIR\m1" "SOD"
    !insertmacro TryData FS "$INSTDIR\base\m1" "SOD"
    !insertmacro TryData FS "$INSTDIR\SPEAR" "SOD"
    !insertmacro TryData FS "$INSTDIR\SOD" "SOD"
    !insertmacro TryData FS "$INSTDIR" "SD1"
    !insertmacro TryData FS "$INSTDIR" "SD2"
    !insertmacro TryData FS "$INSTDIR" "SD3"
    !insertmacro TryData FS "$INSTDIR" "SDM"
FunctionEnd

; The chosen folder has precedence over what was found
!macro TakeFolder TO FROM
    ${If} $${FROM}Mode != ""
        StrCpy $${TO}Mode $${FROM}Mode
        StrCpy $${TO}Source $${FROM}Source
        StrCpy $${TO}Ext $${FROM}Ext
        StrCpy $${TO}Steam $${FROM}Steam
        StrCpy $${TO}Do "1"
    ${EndIf}
!macroend
Function UseChoice
    StrCpy $Choice $INSTDIR
    Call LookAtFolder
    !insertmacro TakeFolder W FW
    !insertmacro TakeFolder S FS
FunctionEnd

; A first suggestion for the folder page
!macro Suggest
    Call LookAtFolder
    ${If} $FWMode != ""
    ${OrIf} $FSMode != ""
        Return
    ${EndIf}
!macroend
Function GuessFolder
    ; What was used the last time
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${NAME}" "DataSource"
    !insertmacro Suggest
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${SPEARNAME}" "DataSource"
    !insertmacro Suggest
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${NAME}" "InstallLocation"
    !insertmacro Suggest
    ReadRegStr $INSTDIR HKCU "${UNINSTKEYS}\${SPEARNAME}" "InstallLocation"
    !insertmacro Suggest
    ; Every game of GOG
    StrCpy $0 0
    next:
        EnumRegKey $1 HKLM "Software\WOW6432Node\GOG.com\Games" $0
        ${If} $1 != ""
            IntOp $0 $0 + 1
            ReadRegStr $INSTDIR HKLM "Software\WOW6432Node\GOG.com\Games\$1" "path"
            !insertmacro Suggest
            Goto next
        ${EndIf}
    StrCpy $INSTDIR "C:\WOLF3D"
    !insertmacro Suggest
    StrCpy $INSTDIR "C:\SPEAR"
    !insertmacro Suggest
    StrCpy $INSTDIR "C:\"
FunctionEnd

Function .onInit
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

    ; /D=folder on the command line, of any release. Nothing else is installed then.
    Call UseChoice
    ${If} $WMode == ""
    ${AndIf} $SMode == ""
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
            !insertmacro TryData S "$WSteam\base\m1" "SOD"
        ${EndIf}

        ${If} $WMode != ""
            StrCpy $WDo "1"
        ${EndIf}
        ${If} $SMode != ""
            StrCpy $SDo "1"
        ${EndIf}
    ${EndIf}

    ${If} $WMode == ""
    ${AndIf} $SMode == ""
        ; Without windows there is nobody to ask
        IfSilent 0 +3
            SetErrorLevel 2
            Quit
        StrCpy $Folder "1"
        Call GuessFolder
        StrCpy $WelcomeText "$(WelcomeOwn)"
    ${Else}
        StrCpy $WelcomeText "$(WelcomeSteam)"
    ${EndIf}
FunctionEnd

; What was found, with boxes to choose
!macro GameLine WHICH NAME Y
    ${NSD_CreateCheckbox} 0 ${Y}u 100% 12u "${NAME}"
    Pop $${WHICH}Box
    ${If} $${WHICH}Mode == ""
        EnableWindow $${WHICH}Box 0
        StrCpy $1 "$(GamesMissing)"
    ${ElseIf} $${WHICH}Mode == "steam"
        StrCpy $1 "$(GamesSteam)"
    ${Else}
        StrCpy $1 "$(GamesOwn)"
    ${EndIf}
    ${If} $${WHICH}Do == "1"
        ${NSD_Check} $${WHICH}Box
    ${EndIf}
    IntOp $2 ${Y} + 13
    ${NSD_CreateLabel} 13u "$2u" 95% 12u "$1"
    Pop $0
!macroend
Function GamesShow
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
    ${Else}
        ; The button says Install if this is the last question
        Call HasOldSaves
        ${If} $R9 == ""
            GetDlgItem $0 $HWNDPARENT 1
            SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
        ${EndIf}
    ${EndIf}
    nsDialogs::Show
FunctionEnd

!macro ReadBox BOX VAR
    ${NSD_GetState} ${BOX} $0
    StrCpy ${VAR} ""
    ${If} $0 == ${BST_CHECKED}
        StrCpy ${VAR} "1"
    ${EndIf}
!macroend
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
        Abort
    ${EndIf}
    ; Back from a later page
    ${If} $Choice != ""
        StrCpy $INSTDIR $Choice
    ${EndIf}
FunctionEnd

; Sets $R9 if there are saved games of the DOS version
Function HasOldSaves
    StrCpy $R9 ""
    ${If} $WDo == "1"
    ${AndIf} ${FileExists} "$WSource\SAVEGAM?.WL6"
        StrCpy $R9 "1"
    ${EndIf}
    ${If} $SDo == "1"
    ${AndIf} ${FileExists} "$SSource\SAVEGAM?.SOD"
        StrCpy $R9 "1"
    ${EndIf}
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
    GetDlgItem $0 $HWNDPARENT 1
    SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
    nsDialogs::Show
FunctionEnd

Function ImportLeave
    !insertmacro ReadBox $ImportBox $Import
FunctionEnd

; The button stays gray until the right folder is chosen
Function .onVerifyInstDir
    Call LookAtFolder
    ${If} $FWMode == ""
    ${AndIf} $FSMode == ""
        Abort
    ${EndIf}
FunctionEnd

; Wolfenstein 3D if both were installed
Function StartGame
    ${If} $WDo == "1"
        ${If} $WMode == "steam"
            ExecShell "open" "steam://rungameid/${APPID}"
            Return
        ${EndIf}
        SetOutPath "$LOCALAPPDATA\Programs\${NAME}"
    ${Else}
        ${If} $SMode == "steam"
            ExecShell "open" "steam://rungameid/${SPEARAPPID}"
            Return
        ${EndIf}
        SetOutPath "$LOCALAPPDATA\Programs\${SPEARNAME}"
    ${EndIf}
    Exec '"$OUTDIR\wolf3dport.exe"'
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

; Everything of the own mode except the saves
!macro RemoveOwn un
Function ${un}RemoveOwn
    Delete "$INSTDIR\wolf3dport.exe"
    Delete "$INSTDIR\wolf3dport-license.txt"
    Delete "$INSTDIR\WOLF3D.EXE"
    Delete "$INSTDIR\WOLF1V.EXE"
    !insertmacro DeleteData WL6
    !insertmacro DeleteData WL3
    !insertmacro DeleteData WL1
    Delete "$INSTDIR\SPEAR.EXE"
    !insertmacro DeleteData SOD
    !insertmacro DeleteData SD1
    !insertmacro DeleteData SD2
    !insertmacro DeleteData SD3
    !insertmacro DeleteData SDM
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
!insertmacro RemoveOwn ""
!insertmacro RemoveOwn "un."

; Files from a disc are write protected, that would be in the way later
!macro CopyData NAME
    CopyFiles /SILENT "$Source\${NAME}.$Ext" "$INSTDIR\${NAME}.$Ext"
    SetFileAttributes "$INSTDIR\${NAME}.$Ext" NORMAL
!macroend
; Only some releases have these
!macro CopyOptional FILE
    ${If} ${FileExists} "$Source\${FILE}"
        CopyFiles /SILENT "$Source\${FILE}" "$INSTDIR\${FILE}"
        SetFileAttributes "$INSTDIR\${FILE}" NORMAL
    ${EndIf}
!macroend

; The missions of Spear of Destiny
!macro CopyMission EXT
    !insertmacro CopyOptional "VSWAP.${EXT}"
    !insertmacro CopyOptional "GAMEMAPS.${EXT}"
    !insertmacro CopyOptional "MAPHEAD.${EXT}"
!macroend

; Installs the game of the variables Mode, Source, Ext, Target, ProgDir, Program, GameName, UninstKey and Icon.
; $R8 is not empty if it did not work.
Function InstallGame
    StrCpy $R8 "1"
    StrCpy $INSTDIR $Target

    ; Ask the program first if it knows this version, it looks into the current folder
    ${If} $Mode == "own"
        InitPluginsDir
        File "/oname=$PLUGINSDIR\check.exe" "${EXE}"
        SetOutPath $Source
        ClearErrors
        ExecWait '"$PLUGINSDIR\check.exe" --checkdata' $0
        SetOutPath $TEMP
        ${If} ${Errors}
        ${OrIf} $0 != 0
            MessageBox MB_OK|MB_ICONSTOP "$(WrongVersion)" /SD IDOK
            SetErrorLevel 5
            Return
        ${EndIf}
    ${EndIf}

    SetOutPath $ProgDir

    ; Steam starts dosbox.exe for Spear of Destiny, so the program takes its place. Keep the first original.
    ${If} $Program == "dosbox.exe"
    ${AndIfNot} ${FileExists} "$ProgDir\dosbox-original.exe"
        ClearErrors
        CopyFiles /SILENT "$ProgDir\dosbox.exe" "$ProgDir\dosbox-original.exe"
        ${If} ${Errors}
        ${OrIfNot} ${FileExists} "$ProgDir\dosbox-original.exe"
            MessageBox MB_OK|MB_ICONSTOP "$(ConfigError)" /SD IDOK
            SetErrorLevel 4
            Return
        ${EndIf}
    ${EndIf}

    ; Asks again as long as the game is running
    retry:
    ClearErrors
    SetOverwrite try
    File "/oname=$Program" "${EXE}"
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        SetErrorLevel 3
        Return
    ${EndIf}
    SetOverwrite on
    File "/oname=wolf3dport-license.txt" "..\license-gpl.txt"

    ${If} $Mode == "steam"
        ${If} $Program != "dosbox.exe"
            ; Keep the first original
            ${IfNot} ${FileExists} "$ProgDir\launcher_settings.cfg.bak"
                CopyFiles /SILENT "$ProgDir\launcher_settings.cfg" "$ProgDir\launcher_settings.cfg.bak"
            ${EndIf}

            StrCpy $R0 "wolf3dport.exe"
            Call SetBinaryPath
            ${If} ${Errors}
                Delete "$ProgDir\wolf3dport.exe"
                Delete "$ProgDir\wolf3dport-license.txt"
                MessageBox MB_OK|MB_ICONSTOP "$(ConfigError)" /SD IDOK
                SetErrorLevel 4
                Return
            ${EndIf}
        ${EndIf}
    ${Else}
        ${If} $Source != $INSTDIR
            ; Only one release at a time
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
            ClearErrors
            !insertmacro CopyData VSWAP
            ; One of the two has the maps, the program finds out which
            !insertmacro CopyOptional "GAMEMAPS.$Ext"
            !insertmacro CopyOptional "MAPTEMP.$Ext"
            !insertmacro CopyData MAPHEAD
            !insertmacro CopyData VGAHEAD
            !insertmacro CopyData VGAGRAPH
            !insertmacro CopyData VGADICT
            !insertmacro CopyData AUDIOHED
            !insertmacro CopyData AUDIOT
            ${If} $GameName == "${SPEARNAME}"
                !insertmacro CopyMission "SD1"
                !insertmacro CopyMission "SD2"
                !insertmacro CopyMission "SD3"
                !insertmacro CopyOptional "SPEAR.EXE"
            ${Else}
                ; These have the startup screen, the port has another one if they are missing
                !insertmacro CopyOptional "WOLF3D.EXE"
                !insertmacro CopyOptional "WOLF1V.EXE"
                ; Texts and demos of the prototypes
                !insertmacro CopyOptional "HELPART.$Ext"
                !insertmacro CopyOptional "ORDERART.$Ext"
                !insertmacro CopyOptional "DEMO0.$Ext"
                !insertmacro CopyOptional "DEMO1.$Ext"
            ${EndIf}
            ${If} ${Errors}
                Call RemoveOwn
                SetOutPath $TEMP
                RMDir $INSTDIR
                MessageBox MB_OK|MB_ICONSTOP "$(CopyError)" /SD IDOK
                SetErrorLevel 6
                Return
            ${EndIf}
        ${EndIf}

        ${If} $Icon == 1
            CreateShortCut "$DESKTOP\$GameName.lnk" "$ProgDir\wolf3dport.exe" "" "$ProgDir\wolf3dport.exe" 1
            CreateShortCut "$SMPROGRAMS\$GameName.lnk" "$ProgDir\wolf3dport.exe" "" "$ProgDir\wolf3dport.exe" 1
        ${Else}
            CreateShortCut "$DESKTOP\$GameName.lnk" "$ProgDir\wolf3dport.exe"
            CreateShortCut "$SMPROGRAMS\$GameName.lnk" "$ProgDir\wolf3dport.exe"
        ${EndIf}
        WriteRegStr HKCU "$UninstKey" "DataSource" "$Source"
    ${EndIf}

    ${If} $Import == "1"
    ${AndIf} ${FileExists} "$Source\SAVEGAM?.$Ext"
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

    WriteUninstaller "$ProgDir\wolf3dport-uninstall.exe"
    WriteRegStr HKCU "$UninstKey" "DisplayName" "$GameName"
    WriteRegStr HKCU "$UninstKey" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "$UninstKey" "Publisher" "wierucha"
    WriteRegStr HKCU "$UninstKey" "DisplayIcon" "$ProgDir\$Program,$Icon"
    WriteRegStr HKCU "$UninstKey" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "$UninstKey" "UninstallString" '"$ProgDir\wolf3dport-uninstall.exe"'
    WriteRegStr HKCU "$UninstKey" "QuietUninstallString" '"$ProgDir\wolf3dport-uninstall.exe" /S'
    WriteRegDWORD HKCU "$UninstKey" "NoModify" 1
    WriteRegDWORD HKCU "$UninstKey" "NoRepair" 1
    WriteRegDWORD HKCU "$UninstKey" "EstimatedSize" 4600
    StrCpy $R8 ""
FunctionEnd

Section
    StrCpy $Imported 0
    StrCpy $NotImported 0
    StrCpy $ImportText ""
    StrCpy $DoneText ""
    StrCpy $R6 ""                       ; something for Steam
    StrCpy $R7 ""                       ; names of the desktop icons

    Call HasOldSaves
    StrCpy $R5 $R9

    ${If} $WDo == "1"
        StrCpy $Mode $WMode
        StrCpy $Source $WSource
        StrCpy $Ext $WExt
        StrCpy $GameName "${NAME}"
        StrCpy $UninstKey "${UNINSTKEYS}\${NAME}"
        StrCpy $Icon 0
        StrCpy $Program "wolf3dport.exe"
        ${If} $Mode == "steam"
            StrCpy $Target $WSteam
            StrCpy $ProgDir "$WSteam\DOSBox"
        ${Else}
            ; The game may be on a disc or in a folder that cannot be changed
            StrCpy $Target "$LOCALAPPDATA\Programs\${NAME}"
            StrCpy $ProgDir $Target
        ${EndIf}
        Call InstallGame
        ${If} $R8 != ""
            StrCpy $WDo ""
        ${ElseIf} $Mode == "steam"
            StrCpy $R6 "1"
        ${Else}
            StrCpy $R7 "$R7$GameName$\r$\n"
        ${EndIf}
    ${EndIf}

    ${If} $SDo == "1"
        StrCpy $Mode $SMode
        StrCpy $Source $SSource
        StrCpy $Ext $SExt
        StrCpy $GameName "${SPEARNAME}"
        StrCpy $UninstKey "${UNINSTKEYS}\${SPEARNAME}"
        StrCpy $Icon 1
        ${If} $Mode == "steam"
            StrCpy $Program "dosbox.exe"
            StrCpy $Target $SSteam
            StrCpy $ProgDir "$SSteam\base"
        ${Else}
            StrCpy $Program "wolf3dport.exe"
            StrCpy $Target "$LOCALAPPDATA\Programs\${SPEARNAME}"
            StrCpy $ProgDir $Target
        ${EndIf}
        Call InstallGame
        ${If} $R8 != ""
            StrCpy $SDo ""
        ${ElseIf} $Mode == "steam"
            StrCpy $R6 "1"
        ${Else}
            StrCpy $R7 "$R7$GameName$\r$\n"
        ${EndIf}
    ${EndIf}

    ${If} "$WDo$SDo" == ""
        Quit
    ${EndIf}

    ${If} $R6 != ""
        StrCpy $DoneText "$(DoneSteam)"
    ${EndIf}
    ${If} $R7 != ""
        StrCpy $DoneText "$DoneText$(DoneOwn)$\r$\n$R7$\r$\n"
    ${EndIf}
    StrCpy $DoneText "$DoneText$(DoneUndo)"

    ${If} $Import == "1"
    ${AndIf} $R5 != ""
        ${If} $Imported == 0
        ${AndIf} $NotImported == 0
            StrCpy $ImportText "Your old saved games were imported before."
        ${ElseIf} $NotImported == 0
            StrCpy $ImportText "Imported saved games: $Imported"
        ${Else}
            StrCpy $ImportText "Imported saved games: $Imported, not possible: $NotImported"
        ${EndIf}
        StrCpy $ImportText "$ImportText$\r$\n$\r$\n"
    ${EndIf}
SectionEnd

Function un.onInit
    ; The uninstaller is next to the program, in the DOSBox folder for Wolfenstein 3D in Steam and
    ; in the base folder for Spear of Destiny
    StrCpy $ProgDir $INSTDIR
    StrCpy $Mode "own"
    StrCpy $Program "wolf3dport.exe"
    StrCpy $GameName "${NAME}"
    ${If} ${FileExists} "$ProgDir\launcher_settings.cfg"
        StrCpy $Mode "steam"
        ${GetParent} "$INSTDIR" $INSTDIR
    ${ElseIf} ${FileExists} "$ProgDir\dosbox-original.exe"
        StrCpy $Mode "steam"
        StrCpy $Program "dosbox.exe"
        StrCpy $GameName "${SPEARNAME}"
        ${GetParent} "$INSTDIR" $INSTDIR
    ${Else}
        ${GetFileName} "$INSTDIR" $0
        ${If} $0 == "${SPEARNAME}"
            StrCpy $GameName "${SPEARNAME}"
        ${EndIf}
    ${EndIf}
    StrCpy $UninstKey "${UNINSTKEYS}\$GameName"
FunctionEnd

Section Uninstall
    ; The game would not start any more if only the program was gone
    ${If} $Mode == "steam"
    ${AndIf} $Program != "dosbox.exe"
        StrCpy $R0 "dosbox.exe"
        Call un.SetBinaryPath
        ${If} ${Errors}
            MessageBox MB_OK|MB_ICONSTOP "$(Running)" /SD IDOK
            Abort
        ${EndIf}
    ${EndIf}

    retry:
    ClearErrors
    Delete "$ProgDir\$Program"
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        Abort
    ${EndIf}
    ${If} $Mode == "steam"
        ${If} $Program == "dosbox.exe"
            Rename "$ProgDir\dosbox-original.exe" "$ProgDir\dosbox.exe"
        ${EndIf}
        Delete "$ProgDir\wolf3dport-license.txt"
        Delete "$ProgDir\launcher_settings.cfg.bak"
    ${Else}
        Call un.RemoveOwn
    ${EndIf}

    MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "$(RemoveSaves)" /SD IDNO IDNO keep
    Delete "$ProgDir\wolf3d.ini"
    ; Only our own files
    Delete "$ProgDir\saves\savegam?.wl?"
    Delete "$ProgDir\saves\savegam?.s??"
    Delete "$ProgDir\saves\savegam.tmp"
    Delete "$ProgDir\saves\config.*"
    Delete "$ProgDir\saves\imported.txt"
    RMDir "$ProgDir\saves"
    keep:

    Delete "$ProgDir\wolf3dport-uninstall.exe"
    ${If} $Mode == "own"
        ; Stays if there are still saves in it
        SetOutPath $TEMP
        RMDir $INSTDIR
    ${EndIf}
    DeleteRegKey HKCU "$UninstKey"
SectionEnd
