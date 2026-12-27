<img src="dist/icon.png" alt="" width="64">

# Wolfenstein 3D Classic Redux 1.2.6

By [wierucha](https://github.com/wierucha)

Unofficial native Windows port of Wolfenstein 3D and Spear of Destiny. It plays like the original and only adds comfort. The Steam versions start from the Steam library as always, any other copy of the games works as well.

The games themselves are not included. Supported are:

- Wolfenstein 3D: the full versions 1.1 to 1.4, the shareware versions 1.0 to 1.4 and the [prototypes](#prototypes)
- Spear of Destiny 1.0 and 1.4, with the missions Return to Danger and Ultimate Challenge if you have them

## Install

1. Download `Wolfenstein-3D-Classic-Redux-Setup.exe` from the Releases page and open it.
2. It finds the Steam versions of both games by itself. For any other copy, choose the folder of the game.
3. Press Play in Steam, or use the new icon on the desktop.

Windows may warn about an unknown publisher, because the installer is not signed: click More info, Run anyway. To go back, uninstall it in the Windows settings.

Without the installer: for Steam, copy the `DOSBox` folder from the zip into `steamapps\common\Wolfenstein 3D` and replace `launcher_settings.cfg`. For Spear of Destiny in Steam, rename `dosbox.exe` in its `base` folder and put `wolf3dport.exe` there as `dosbox.exe`. For any other copy, put `wolf3dport.exe` next to `VSWAP.WL6` or `VSWAP.SOD` and start it.

## Steam Deck (experimental)

1. In Desktop Mode, download `Install-on-Steam-Deck.desktop` from the Releases page and double-click it. Choose Execute or Continue if it asks.
2. It finds the Steam versions of both games, also on an SD card, and installs the port. Open it again to update or to go back to the original.
3. Go back to Gaming Mode and press Play.

If the buttons do not work, choose the template Gamepad With Joystick Trackpad in the controller settings of the game in Steam. If the game does not start, choose Proton Experimental under Compatibility in its properties.

To type a name with the keyboard of the Steam Deck, press STEAM+X. The game pauses when the Steam Deck goes to sleep.

Without the installer: rename `Launcher.exe` in the `DOSBox` folder of Wolfenstein 3D and put `wolf3dport.exe` there as `Launcher.exe`. Spear of Destiny works like on Windows. To install without the internet, download `classic-redux-steam-deck.sh` and run it with `bash`.

## Features

- Starts with Play in Steam or from the desktop, with the original startup screens
- All missions of Spear of Destiny in one game, chosen under New Game
- Xbox and PlayStation controllers and the Steam Deck: analog movement, vibration, hot-plugging, matching button prompts (can also be chosen under Controller Options), remapping
- Keyboard and mouse controls of the 1992 version by default, can be changed in the menu
- Quick load and quick save, the last three quick saves are kept in the list
- Saved games can be renamed and deleted
- On-screen keyboard to type names with a controller
- The installer can import the saved games of the DOS version
- Smooth motion on any screen, can be switched off
- Four levels of detail, from the big pixels of 1992 to a sharp picture, original 4:3 or widescreen
- Original sound effects and AdLib music, with volume sliders
- Fixes for bugs of the original

Optional, under Settings in the menu:

- Map of the places you have seen (Tab or D-pad up)
- Counter of kills, secrets and treasure
- Easier pickups
- Wall bump sound on or off
- One sound at a time, like in 1992

| Xbox | PlayStation, Steam Deck in brackets if different | Action |
| --- | --- | --- |
| Left stick / right stick | Left stick / right stick | Move and strafe / turn |
| RT | R2 | Fire |
| A, X | Cross, Square (A, X) | Open doors, push walls |
| LB / RB | L1 / R1 | Previous / next weapon |
| D-pad | D-pad | Map (up), show or hide the counter (down), if they are on in the settings |
| Start / Back | Options / touchpad (Menu / View) | Menu / pause |
| LB / RB in the menu | L1 / R1 in the menu | Quick load / quick save |
| X / Y in the save list | Square / Triangle (X / Y) in the save list | Delete / rename |

A PS3 controller works with vibration through [DsHidMini](https://github.com/nefarius/DsHidMini), and [BthPS3](https://github.com/nefarius/BthPS3) for Bluetooth. Set DsHidMini to SXS mode, so that Steam sees a PS3 controller and the game shows the PlayStation buttons.

## Prototypes

Put `wolf3dport.exe` into the folder of the prototype and start it. Each one has its own rules, levels, sounds and screens:

- Wolfenstein 3D of March 12, March 14, April 13, April 16, May 14 and May 30, 1992
- Rise of the Triad of September 1993, still inside Wolfenstein 3D, with textured floors and ceilings
- Rise of the Triad of November 1993, the first one with an engine of its own

With a controller, D-pad left and right go to the previous and next level in the prototypes, except in the last one with its single level.

| Key in Rise of the Triad of September 1993 | Xbox / PlayStation | Action |
| --- | --- | --- |
| Tab+W | D-pad left / right | Go to a map: 1 to 10, or 61 to 66 (61 is empty) |
| C / F | Y / Triangle held + D-pad up / down | Next ceiling / floor texture |
| 7 / 8 / 9 / 0 | D-pad down | Textures on both / floor / ceiling / none |
| M / L | Y / Triangle held + D-pad left / right | Add a guard / dog |

The one of November 1993 is a walk through a level that is far from finished: no sound, no shots, and doors do not stop you.

| Key in Rise of the Triad of November 1993 | Xbox / PlayStation | Action |
| --- | --- | --- |
| Backspace | D-pad up | Map, zoom with - and = or the right stick |
| Enter | D-pad down | Textured floors and ceilings on or off |
| 7 / 8, - / =, 9 / 0 | | Size of the view, its width, its height |

Detail, widescreen and smooth motion are under Change View in its menu.

## Build

Needs CMake and MinGW-w64, SDL is downloaded automatically:

```
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To cross-compile on Linux, add `-DCMAKE_TOOLCHAIN_FILE=tools/mingw.cmake`. The installer is built with NSIS, see `installer/installer.nsi`, the one for the Steam Deck with `installer/pack-steam-deck.sh`.

## Credits

Wolfenstein 3D Classic Redux by [wierucha](https://github.com/wierucha). Based on [Intenseflow](https://github.com/fabiangreffrath/intenseflow) by Fabian Greffrath and Wolf4SDL by Moritz "Ripper" Kroll, original source by id Software. Uses [SDL](https://www.libsdl.org) 3.4.22. GPL-2.0, see `license-gpl.txt`.

Not affiliated with id Software, Bethesda, Valve, Microsoft or Sony.
