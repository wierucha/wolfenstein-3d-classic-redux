; Installer for Wolfenstein 3D Classic Redux. Finds the game in the Steam libraries by itself.
; Otherwise the player chooses the folder of any other release, its data files are copied then.
; Build: makensis -DVERSION=1.1.0 -DEXE=path\wolf3dport.exe -DOUT=Wolfenstein-3D-Classic-Redux-Setup.exe installer.nsi

Unicode true
Target amd64-unicode
SetCompressor /SOLID lzma

!include MUI2.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!include WordFunc.nsh
!include nsDialogs.nsh

!define NAME "Wolfenstein 3D Classic Redux"
!define APPID 2270
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${NAME}"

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

Var Found
Var Choice         ; the folder the player chose
Var Mode           ; steam, own = any other release
Var SteamDir
Var Source         ; folder with the data files
Var Ext            ; and their extension
Var Target         ; becomes $INSTDIR, the folder page still changes that after its leave function
Var ProgDir        ; folder of wolf3dport.exe
Var WelcomeText
Var DoneText
Var ImportBox
Var Import         ; 1 = import the old saves
Var ImportText     ; what became of them

!define MUI_ICON "..\dist\wolf3dport.ico"
!define MUI_UNICON "..\dist\wolf3dport.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "$(WelcomeTitle)"
!define MUI_WELCOMEPAGE_TEXT "$WelcomeText"
!define MUI_PAGE_CUSTOMFUNCTION_SHOW WelcomeShow
!insertmacro MUI_PAGE_WELCOME

; Only shown if the game was not found
!define MUI_PAGE_CUSTOMFUNCTION_PRE SkipIfFound
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE UseChoice
!define MUI_PAGE_HEADER_TEXT "$(FolderTitle)"
!define MUI_PAGE_HEADER_SUBTEXT "$(FolderSubtitle)"
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(FolderText)"
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "Wolfenstein 3D"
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
LangString WelcomeSteam ${LANG_ENGLISH} "This makes your Steam copy of Wolfenstein 3D work better on modern computers, with support for Xbox and PlayStation controllers.$\r$\n$\r$\nYou keep starting the game in Steam as always. Nothing of the original game is deleted, and you can undo this at any time.$\r$\n$\r$\nIt is for Wolfenstein 3D only. To play Spear of Destiny in Steam, uninstall Classic Redux first.$\r$\n$\r$\nPlease close the game first if it is running."
LangString WelcomeOwn ${LANG_ENGLISH} "This makes Wolfenstein 3D work better on modern computers, with support for Xbox and PlayStation controllers.$\r$\n$\r$\nThe Steam version was not found on this computer. You can use any other copy of the game: just choose its folder in the next step.$\r$\n$\r$\nIf you have the game in Steam, close this window, install it there and start this setup again."
LangString FolderTitle ${LANG_ENGLISH} "Where is your Wolfenstein 3D?"
LangString FolderSubtitle ${LANG_ENGLISH} "Choose the folder or the disc with the game."
LangString FolderText ${LANG_ENGLISH} "Click Browse and choose the folder where Wolfenstein 3D is installed. It has files like VSWAP.WL6 or VSWAP.WL1.$\r$\n$\r$\nYou can click Next as soon as the game is found there. Your folder is not changed: the files that are needed are copied."
LangString DoneTitle ${LANG_ENGLISH} "All done!"
LangString DoneSteam ${LANG_ENGLISH} "From now on just click Play in Steam.$\r$\n$\r$\nIf the old version ever comes back, run this setup again. To undo this, open Windows Settings, Apps and uninstall ${NAME}."
LangString DoneOwn ${LANG_ENGLISH} "From now on start the game with the new icon on your desktop or in the Start menu.$\r$\n$\r$\nTo remove it, open Windows Settings, Apps. Your old copy of the game stays as it is."
LangString ImportTitle ${LANG_ENGLISH} "Your saved games"
LangString ImportSubtitle ${LANG_ENGLISH} "Continue where you left off in the old version."
LangString ImportInfo ${LANG_ENGLISH} "Saved games of the old DOS version were found. They can be copied to the new version, so that you can continue them.$\r$\n$\r$\nThe old files are not changed, and games you saved in the new version are not overwritten."
LangString ImportCheck ${LANG_ENGLISH} "Import my old saved games"
LangString PlayNow ${LANG_ENGLISH} "Play now"
LangString Running ${LANG_ENGLISH} "The game is still running, or its folder cannot be changed. Close the game and click Retry."
LangString ConfigError ${LANG_ENGLISH} "The settings of the Steam launcher could not be changed. Nothing was installed."
LangString WrongVersion ${LANG_ENGLISH} "This version of Wolfenstein 3D is not known or was modified, so it cannot be used. Nothing was installed.$\r$\n$\r$\nThe full versions 1.1 to 1.4, the shareware versions 1.0 to 1.4, the prototypes from 1992 and the one of Rise of the Triad work."
LangString CopyError ${LANG_ENGLISH} "The files of the game could not be copied. Nothing was installed."
LangString RemoveSaves ${LANG_ENGLISH} "Do you also want to delete your saved games and settings of ${NAME}?"

; ---------------------------------------------------------------------------
; Finding the game

; Uses the folder in $0 if the Steam version is there
!macro TryFolder
    ${If} $Found == ""
    ${AndIf} $0 != ""
    ${AndIf} ${FileExists} "$0\DOSBox\Launcher.exe"
    ${AndIf} ${FileExists} "$0\DOSBox\launcher_settings.cfg"
    ${AndIf} ${FileExists} "$0\base\VSWAP.WL6"
        StrCpy $Found $0
    ${EndIf}
!macroend

; Looks into the libraries of the Steam folder in $1
Function TrySteam
    ${If} $1 == ""
    ${OrIf} $Found != ""
        Return
    ${EndIf}
    ${WordReplace} $1 "/" "\" "+" $1
    StrCpy $0 "$1\steamapps\common\Wolfenstein 3D"
    !insertmacro TryFolder

    ; Every other drive is listed as:  "path"  "D:\\SteamLibrary"
    ClearErrors
    FileOpen $2 "$1\steamapps\libraryfolders.vdf" r
    IfErrors done
    next:
        ClearErrors
        FileRead $2 $3
        IfErrors close
        ${If} $Found != ""
            Goto close
        ${EndIf}
        ClearErrors
        ${WordFind2X} $3 '"path"' '$\n' "E+1" $4
        IfErrors next
        ClearErrors
        ${WordFind} $4 '"' "E+2" $5
        IfErrors 0 +2
            StrCpy $5 ""
        ${WordReplace} $5 "\\" "\" "+" $5
        StrCpy $0 "$5\steamapps\common\Wolfenstein 3D"
        !insertmacro TryFolder
        Goto next
    close:
        FileClose $2
    done:
FunctionEnd

; Looks at $INSTDIR. Sets Mode, Source and Ext, Mode is empty if there is no game.
!macro TryData DIR EXT
    ${If} $Mode == ""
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
            StrCpy $Mode "own"
            StrCpy $Source "${DIR}"
            StrCpy $Ext "${EXT}"
        ${EndIf}
    ${EndIf}
!macroend
!macro TrySteamDir DIR
    ${If} $Mode == ""
    ${AndIf} ${FileExists} "${DIR}\DOSBox\Launcher.exe"
    ${AndIf} ${FileExists} "${DIR}\DOSBox\launcher_settings.cfg"
    ${AndIf} ${FileExists} "${DIR}\base\VSWAP.WL6"
        StrCpy $Mode "steam"
        StrCpy $SteamDir "${DIR}"
        StrCpy $Source "${DIR}\base"
        StrCpy $Ext "WL6"
    ${EndIf}
!macroend

Function LookAtFolder
    StrCpy $Mode ""
    ${If} $INSTDIR == ""
        Return
    ${EndIf}
    ; The folder of the Steam version, or DOSBox or base in it
    !insertmacro TrySteamDir "$INSTDIR"
    ${If} $Mode == ""
        ${GetParent} "$INSTDIR" $SteamDir
        !insertmacro TrySteamDir "$SteamDir"
    ${EndIf}
    !insertmacro TryData "$INSTDIR" "WL6"
    !insertmacro TryData "$INSTDIR\base" "WL6"
    !insertmacro TryData "$INSTDIR\WOLF3D" "WL6"
    !insertmacro TryData "$INSTDIR" "WL3"
    !insertmacro TryData "$INSTDIR\WOLF3D" "WL3"
    !insertmacro TryData "$INSTDIR" "WL1"
    !insertmacro TryData "$INSTDIR\WOLF3D" "WL1"
FunctionEnd

; Sets the target after LookAtFolder
Function UseChoice
    StrCpy $Choice $INSTDIR
    Call LookAtFolder
    ${If} $Mode == "steam"
        StrCpy $Target $SteamDir
        StrCpy $ProgDir "$SteamDir\DOSBox"
        StrCpy $DoneText "$(DoneSteam)"
    ${ElseIf} $Mode == "own"
        ; The game may be on a disc or in a folder that cannot be changed
        StrCpy $Target "$LOCALAPPDATA\Programs\${NAME}"
        StrCpy $ProgDir $Target
        StrCpy $DoneText "$(DoneOwn)"
    ${EndIf}
FunctionEnd

; A first suggestion for the folder page
Function GuessFolder
    ; What was used the last time
    ReadRegStr $INSTDIR HKCU "${UNINSTKEY}" "DataSource"
    Call LookAtFolder
    ${If} $Mode != ""
        Return
    ${EndIf}
    ReadRegStr $INSTDIR HKCU "${UNINSTKEY}" "InstallLocation"
    Call LookAtFolder
    ${If} $Mode != ""
        Return
    ${EndIf}
    ; Every game of GOG
    StrCpy $0 0
    next:
        EnumRegKey $1 HKLM "Software\WOW6432Node\GOG.com\Games" $0
        ${If} $1 != ""
            IntOp $0 $0 + 1
            ReadRegStr $INSTDIR HKLM "Software\WOW6432Node\GOG.com\Games\$1" "path"
            Call LookAtFolder
            ${If} $Mode != ""
                Return
            ${EndIf}
            Goto next
        ${EndIf}
    StrCpy $INSTDIR "C:\WOLF3D"
    Call LookAtFolder
    ${If} $Mode == ""
        StrCpy $INSTDIR "C:\"
    ${EndIf}
FunctionEnd

Function .onInit
    StrCpy $Found ""
    StrCpy $Choice ""
    StrCpy $ImportText ""
    SetRegView 64

    ; Without windows the saves are imported unless /NOSAVES is given
    StrCpy $Import "1"
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/NOSAVES" $1
    ${IfNot} ${Errors}
        StrCpy $Import "0"
    ${EndIf}

    ; /D=folder on the command line, of any release
    Call LookAtFolder
    ${If} $Mode != ""
        StrCpy $Found $INSTDIR
    ${EndIf}

    ; Steam registers every installed game here
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Steam App ${APPID}" "InstallLocation"
    !insertmacro TryFolder
    ReadRegStr $1 HKCU "Software\Valve\Steam" "SteamPath"
    Call TrySteam
    ReadRegStr $1 HKLM "Software\WOW6432Node\Valve\Steam" "InstallPath"
    Call TrySteam
    StrCpy $1 "$PROGRAMFILES32\Steam"
    Call TrySteam

    ${If} $Found != ""
        StrCpy $INSTDIR $Found
        Call UseChoice
    ${Else}
        ; Without windows there is nobody to ask
        IfSilent 0 +3
            SetErrorLevel 2
            Quit
        Call GuessFolder
    ${EndIf}

    ${If} $Found != ""
    ${AndIf} $Mode == "steam"
        StrCpy $WelcomeText "$(WelcomeSteam)"
    ${Else}
        StrCpy $WelcomeText "$(WelcomeOwn)"
    ${EndIf}
FunctionEnd

Function SkipIfFound
    ${If} $Found != ""
        Abort
    ${EndIf}
    ; Back from a later page
    ${If} $Choice != ""
        StrCpy $INSTDIR $Choice
    ${EndIf}
FunctionEnd

; The button says Install if this is the last question
Function WelcomeShow
    Call HasOldSaves
    ${If} $Found != ""
    ${AndIf} $R9 == ""
        GetDlgItem $0 $HWNDPARENT 1
        SendMessage $0 ${WM_SETTEXT} 0 "STR:$(^InstallBtn)"
    ${EndIf}
FunctionEnd

; Sets $R9 if there are saved games of the DOS version
Function HasOldSaves
    StrCpy $R9 ""
    ${If} ${FileExists} "$Source\SAVEGAM?.WL6"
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
    ${NSD_GetState} $ImportBox $0
    ${If} $0 == ${BST_CHECKED}
        StrCpy $Import "1"
    ${Else}
        StrCpy $Import "0"
    ${EndIf}
FunctionEnd

; The button stays gray until the right folder is chosen
Function .onVerifyInstDir
    Call LookAtFolder
    ${If} $Mode == ""
        Abort
    ${EndIf}
FunctionEnd

Function StartGame
    ${If} $Mode == "steam"
        ExecShell "open" "steam://rungameid/${APPID}"
    ${Else}
        SetOutPath $ProgDir
        Exec '"$ProgDir\wolf3dport.exe"'
    ${EndIf}
FunctionEnd

; ---------------------------------------------------------------------------
; The Steam launcher starts the program after BinaryPath= in launcher_settings.cfg.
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
    Delete "$DESKTOP\${NAME}.lnk"
    Delete "$SMPROGRAMS\${NAME}.lnk"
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

Section
    StrCpy $INSTDIR $Target

    ; Ask the program first if it knows this version, it looks into the current folder
    ${If} $Mode == "own"
        InitPluginsDir
        File "/oname=$PLUGINSDIR\check.exe" "${EXE}"
        SetOutPath $Source
        ClearErrors
        ExecWait '"$PLUGINSDIR\check.exe" --checkdata' $0
        ${If} ${Errors}
        ${OrIf} $0 != 0
            SetOutPath $TEMP
            MessageBox MB_OK|MB_ICONSTOP "$(WrongVersion)" /SD IDOK
            SetErrorLevel 5
            Quit
        ${EndIf}
    ${EndIf}

    SetOutPath $ProgDir

    ; Asks again as long as the game is running
    retry:
    ClearErrors
    SetOverwrite try
    File "/oname=wolf3dport.exe" "${EXE}"
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
        SetErrorLevel 3
        Quit
    ${EndIf}
    SetOverwrite on
    File "/oname=wolf3dport-license.txt" "..\license-gpl.txt"

    ${If} $Mode == "steam"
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
            Quit
        ${EndIf}
    ${Else}
        ${If} $Source != $INSTDIR
            ; Only one release at a time
            Delete "$INSTDIR\WOLF3D.EXE"
            Delete "$INSTDIR\WOLF1V.EXE"
            !insertmacro DeleteData WL6
            !insertmacro DeleteData WL3
            !insertmacro DeleteData WL1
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
            ; These have the startup screen, the port has another one if they are missing
            !insertmacro CopyOptional "WOLF3D.EXE"
            !insertmacro CopyOptional "WOLF1V.EXE"
            ; Texts and demos of the prototypes
            !insertmacro CopyOptional "HELPART.$Ext"
            !insertmacro CopyOptional "ORDERART.$Ext"
            !insertmacro CopyOptional "DEMO0.$Ext"
            !insertmacro CopyOptional "DEMO1.$Ext"
            ${If} ${Errors}
                Call RemoveOwn
                SetOutPath $TEMP
                RMDir $INSTDIR
                MessageBox MB_OK|MB_ICONSTOP "$(CopyError)" /SD IDOK
                SetErrorLevel 6
                Quit
            ${EndIf}
        ${EndIf}

        CreateShortCut "$DESKTOP\${NAME}.lnk" "$ProgDir\wolf3dport.exe"
        CreateShortCut "$SMPROGRAMS\${NAME}.lnk" "$ProgDir\wolf3dport.exe"
        WriteRegStr HKCU "${UNINSTKEY}" "DataSource" "$Source"
    ${EndIf}

    Call HasOldSaves
    ${If} $Import == "1"
    ${AndIf} $R9 != ""
        SetOutPath $Source
        ClearErrors
        ExecWait '"$ProgDir\wolf3dport.exe" --importsaves' $0
        SetOutPath $ProgDir
        ${If} ${Errors}
            StrCpy $0 256
        ${EndIf}
        ; Number of imported saves plus 256 times the number of failed ones
        IntOp $1 $0 & 255
        IntOp $2 $0 / 256
        ${If} $1 == 0
        ${AndIf} $2 == 0
            StrCpy $ImportText "Your old saved games were imported before."
        ${ElseIf} $2 == 0
            StrCpy $ImportText "Imported saved games: $1"
        ${Else}
            StrCpy $ImportText "Imported saved games: $1, not possible: $2"
        ${EndIf}
        StrCpy $ImportText "$ImportText$\r$\n"
        StrCpy $ImportText "$ImportText$\r$\n"
    ${EndIf}

    WriteUninstaller "$ProgDir\wolf3dport-uninstall.exe"
    WriteRegStr HKCU "${UNINSTKEY}" "DisplayName" "${NAME}"
    WriteRegStr HKCU "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${UNINSTKEY}" "Publisher" "wierucha"
    WriteRegStr HKCU "${UNINSTKEY}" "DisplayIcon" "$ProgDir\wolf3dport.exe"
    WriteRegStr HKCU "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINSTKEY}" "UninstallString" '"$ProgDir\wolf3dport-uninstall.exe"'
    WriteRegStr HKCU "${UNINSTKEY}" "QuietUninstallString" '"$ProgDir\wolf3dport-uninstall.exe" /S'
    WriteRegDWORD HKCU "${UNINSTKEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINSTKEY}" "NoRepair" 1
    WriteRegDWORD HKCU "${UNINSTKEY}" "EstimatedSize" 4600
SectionEnd

Function un.onInit
    ; The uninstaller is next to the program, for Steam that is the DOSBox folder of the game
    StrCpy $ProgDir $INSTDIR
    StrCpy $Mode "own"
    ${If} ${FileExists} "$ProgDir\launcher_settings.cfg"
        StrCpy $Mode "steam"
        ${GetParent} "$INSTDIR" $INSTDIR
    ${EndIf}
FunctionEnd

Section Uninstall
    ; The game would not start any more if only the program was gone
    ${If} $Mode == "steam"
        StrCpy $R0 "dosbox.exe"
        Call un.SetBinaryPath
        ${If} ${Errors}
            MessageBox MB_OK|MB_ICONSTOP "$(Running)" /SD IDOK
            Abort
        ${EndIf}
    ${EndIf}

    retry:
    ClearErrors
    Delete "$ProgDir\wolf3dport.exe"
    ${If} ${Errors}
        MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(Running)" /SD IDCANCEL IDRETRY retry
    ${EndIf}
    ${If} $Mode == "steam"
        Delete "$ProgDir\wolf3dport-license.txt"
        Delete "$ProgDir\launcher_settings.cfg.bak"
    ${Else}
        Call un.RemoveOwn
    ${EndIf}

    MessageBox MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2 "$(RemoveSaves)" /SD IDNO IDNO keep
    Delete "$ProgDir\wolf3d.ini"
    ; Only our own files
    Delete "$ProgDir\saves\savegam?.wl?"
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
    DeleteRegKey HKCU "${UNINSTKEY}"
SectionEnd
