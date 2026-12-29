# Wolfenstein 3D Classic Redux

An unofficial native Windows port of **Wolfenstein 3D** and **Spear of Destiny**, designed to preserve the original gameplay while adding modern conveniences.

Play the games as they were in 1992, with support for Xbox and PlayStation controllers, Steam integration, improved display options, quick saves, and more.

**The original game files are required and are not included.**

* [Supported game versions](#supported-game-versions)
* [Installation](#installation)
* [Features](#features)
* [Controller reference](#controller-reference)
* [Prototypes](#prototypes)
* [Building from source](#building-from-source)
* [Roadmap: v1.3.0](#roadmap-v130)
* [Credits and license](#credits-and-license)

## Supported game versions

* **Wolfenstein 3D:** Full versions 1.1-1.4, shareware versions 1.0-1.4, and the [historical prototypes](#prototypes).
* **Spear of Destiny:** Versions 1.0 and 1.4, including the Return to Danger and Ultimate Challenge missions, if you have them.

The Steam editions work with your existing Steam installations. Other supported copies can be selected manually during installation.

## Installation

### Windows installer

1. Download `Wolfenstein-3D-Classic-Redux-Setup.exe` from the [Releases](https://github.com/wierucha/wolfenstein-3d-classic-redux/releases) page and run it.
2. The installer automatically detects Steam installations of both games. For other copies, select the game folder manually.
3. Launch the game from Steam or use the new desktop shortcut.

Windows may display a warning because the installer is not digitally signed. If you trust the download, select **More info** and then **Run anyway**.

To remove the port, uninstall it through Windows Settings.

### Manual installation on Windows

For the Steam version of Wolfenstein 3D:

1. Copy the `DOSBox` folder from the downloaded archive into `steamapps\common\Wolfenstein 3D`.
2. Replace `launcher_settings.cfg` when prompted.

For the Steam version of Spear of Destiny:

1. Open the game's `base` folder.
2. Rename `dosbox.exe`.
3. Copy `wolf3dport.exe` into the folder and rename it to `dosbox.exe`.

For other installations, copy `wolf3dport.exe` into the game folder, alongside `VSWAP.WL6` or `VSWAP.SOD`, and run it.

### Steam Deck (experimental)

1. Switch to Desktop Mode.
2. Download `Install-on-Steam-Deck.desktop` from the [Releases](https://github.com/wierucha/wolfenstein-3d-classic-redux/releases) page and double-click it. Choose **Execute** or **Continue** if prompted.
3. The installer detects the Steam versions of both games, including installations on an SD card, and installs the port.
4. Return to Gaming Mode and launch the game from Steam.

Run the installer again to update the port or restore the original installation.

If the controller buttons do not work, open the game's controller settings in Steam and select the **Gamepad With Joystick Trackpad** layout.

If the game does not start, open its properties in Steam, go to **Compatibility**, and select **Proton Experimental**.

To open the Steam Deck's on-screen keyboard when entering a name, press **STEAM + X**. The game pauses when the Steam Deck goes to sleep.

### Manual installation on Steam Deck

For Wolfenstein 3D, open the `DOSBox` folder in the game's installation directory, rename `Launcher.exe`, and copy `wolf3dport.exe` into the folder as `Launcher.exe`.

Spear of Destiny can be installed using the same manual procedure as on Windows.

For an offline installation, download `classic-redux-steam-deck.sh` and run it with `bash`.

## Features

### Gameplay and saves

* Launches from Steam or the desktop, with the original startup screens.
* All Spear of Destiny missions are available from a single game menu.
* Quick save and quick load.
* The three most recent quick saves are kept in the list.
* Saved games can be renamed and deleted.
* The installer can import saved games from the DOS version.
* Fixes for bugs in the original games.

### Controls

* Xbox and PlayStation controller support, including the Steam Deck.
* Analog movement, vibration, and hot-plugging.
* Matching button prompts, with the option to choose a controller type under **Controller Options**.
* Controller remapping.
* Keyboard and mouse controls based on the 1992 versions, configurable in the game menu.
* An on-screen keyboard for entering names with a controller.

### Display

* Smooth movement on any display, with the option to turn it off.
* Four levels of visual detail, from the large pixels of the original 1992 games to a sharper image.
* Original 4:3 aspect ratio or widescreen.

### Audio

* Original sound effects and AdLib music.
* Separate volume controls.

### Optional features

The following options can be enabled or disabled under **Settings** in the game menu:

* Automap showing the areas you have explored (Tab or D-pad up).
* Counters for kills, secrets, and treasure.
* Easier pickups.
* Wall-bump sound.
* Limit digitized sound playback to one sound at a time, as in the original 1992 games.

## Controller reference

|Xbox controller|PlayStation controller|Action|
|-|-|-|
|Left stick / right stick|Left stick / right stick|Move and strafe / turn|
|RT|R2|Fire|
|A / X|Cross / Square|Open doors / push walls|
|LB / RB|L1 / R1|Previous / next weapon|
|D-pad|D-pad|Up: map; down: show or hide the counters, if enabled in Settings|
|Start / Back|Options / touchpad (Steam Deck: Menu / View)|Menu / pause|
|LB / RB in the menu|L1 / R1 in the menu|Quick load / quick save|
|X / Y in the save list|Square / Triangle (Steam Deck: X / Y)|Delete / rename|

A PS3 controller supports vibration through [DsHidMini](https://github.com/nefarius/DsHidMini). For Bluetooth support, install [BthPS3](https://github.com/nefarius/BthPS3) as well.

Set DsHidMini to **SXS mode** so Steam recognizes the controller as a PS3 controller and the game displays PlayStation button prompts.

## Prototypes

To run a prototype, copy `wolf3dport.exe` into its folder and start it. Each prototype has its own rules, levels, sounds, and screens.

Supported prototypes:

* Wolfenstein 3D: March 12, March 14, April 13, April 16, May 14, and May 30, 1992.
* Rise of the Triad: September 1993, still based on the Wolfenstein 3D engine, with textured floors and ceilings.
* Rise of the Triad: November 1993, the first version with its own engine.

With a controller, use D-pad left and right to move to the previous or next level in the prototypes. This does not apply to the November 1993 version, which has only one level.

### Rise of the Triad - September 1993

|Keyboard|Xbox / PlayStation|Action|
|-|-|-|
|Tab + W|D-pad left / right|Go to a map: 1-10 or 61-66 (map 61 is empty)|
|C / F|Hold Y / Triangle + D-pad up / down|Change the ceiling / floor texture|
|7 / 8 / 9 / 0|D-pad down|Textures on both / floor / ceiling / none|
|M / L|Hold Y / Triangle + D-pad left / right|Add a guard / dog|

### Rise of the Triad - November 1993

This version is a walkthrough of an unfinished level. It has no sound or weapons, and doors do not stop the player.

|Keyboard|Xbox / PlayStation|Action|
|-|-|-|
|Backspace|D-pad up|Show the map; zoom with `-` and `=` or the right stick|
|Enter|D-pad down|Toggle textured floors and ceilings|
|7 / 8, `-` / `=`, 9 / 0|-|Change the view size, width, and height|

Detail, widescreen, and smooth movement settings are available under **Change View** in the menu.

## Building from source

### Requirements

* CMake
* Ninja
* MinGW-w64

SDL is downloaded automatically during the build.

### Build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To cross-compile on Linux, add the MinGW toolchain file:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=tools/mingw.cmake
cmake --build build
```

The Windows installer is built with NSIS. Its script is `installer/installer.nsi`.

The Steam Deck installer is defined in `installer/pack-steam-deck.sh`.

## Roadmap: v1.3.0

The following work is planned for v1.3.0. Some items involve substantial porting and testing, so details may change as development progresses.

### Game versions

1. **Spear of Destiny demo**

   * The demo already starts, and both levels load.
   * Title and ending screens still need to be checked.
2. **Spear of Destiny beta**

   * Connect its own graphics, title screen, high scores, and ending.
3. **Japanese PC-98 version**

   * Preserve all Japanese text.
   * Keep the settings screens consistent with the other games, using the matching thin font.
   * Make the "ESC EXITS" prompt follow the active controller.
4. **Mac Classic**

   * Add support for its own graphics, weapons, levels, and music.
   * This is the largest item in the v1.3.0 roadmap.
5. **DOS version testing**

   * Test the port with every known DOS version of the games.

### New features

Each feature will have its own toggle in the settings.

6. **Pause music**

   * Keep the music playing at 30% volume while the game is paused.
7. **Autosave**

   * Automatically save the game at the start of each floor.

### Platforms and installation

8. **macOS on Apple silicon**

   * Test the port on an Apple silicon Mac, starting with a MacBook Air M4.
9. **Steam Deck (experimental)**

   * Further test and refine the existing Steam Deck support.
10. **Steam Deck touchscreen**

    * Allow players to tap menu items to select them.
11. **Installation**

    * Provide both an installer and a manual installation option on every supported system.

## Credits and license

Wolfenstein 3D Classic Redux by [wierucha](https://github.com/wierucha).

Based on [Intenseflow](https://github.com/fabiangreffrath/intenseflow) by Fabian Greffrath and Wolf4SDL by Moritz "Ripper" Kroll, with the original source code by id Software.

Uses [SDL](https://www.libsdl.org) 3.4.22.

Licensed under GPL-2.0. See `license-gpl.txt` for details.

Not affiliated with id Software, Bethesda, Valve, Microsoft, or Sony.
