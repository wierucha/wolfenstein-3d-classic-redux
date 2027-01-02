# Wolfenstein 3D Classic Redux

An unofficial native Windows port of **Wolfenstein 3D** and **Spear of Destiny**, designed to preserve the original gameplay while adding modern conveniences.

Play the games as they were in 1992, with Xbox and PlayStation controller support, Steam integration, improved display options, quick saves, and more.

**The original game files are required and are not included.**

* [Supported game versions](#supported-game-versions)
* [Installation](#installation)
* [Features](#features)
* [Prototypes](#prototypes)
* [Building from source](#building-from-source)
* [Credits and license](#credits-and-license)

## Screenshots

<p align="center">
  <a href="screenshots/01-dos-wolfenstein3d.png">
    <img src="screenshots/01-dos-wolfenstein3d.png" width="32%" alt="Wolfenstein 3D DOS gameplay">
  </a>
  <a href="screenshots/05-macintosh-wolfenstein3d.png">
    <img src="screenshots/05-macintosh-wolfenstein3d.png" width="32%" alt="Wolfenstein 3D Macintosh gameplay">
  </a>
  <a href="screenshots/06-macintosh-menus.png">
    <img src="screenshots/06-macintosh-menus.png" width="32%" alt="Macintosh version menus">
  </a>
</p>
<p align="center">
  <a href="screenshots/07-snes-wolfenstein3d.png">
    <img src="screenshots/07-snes-wolfenstein3d.png" width="32%" alt="Wolfenstein 3D Super Nintendo gameplay">
  </a>
  <a href="screenshots/09-snes-menus.png">
    <img src="screenshots/09-snes-menus.png" width="32%" alt="Super Nintendo version menus">
  </a>
  <a href="screenshots/10-pc98-japanese-menus.png">
    <img src="screenshots/10-pc98-japanese-menus.png" width="32%" alt="PC-98 Japanese menus">
  </a>
</p>

## Supported game versions

* **Wolfenstein 3D for DOS:** Full versions 1.1-1.4, shareware versions 1.0-1.4, and the [historical prototypes](#prototypes).
* **Spear of Destiny:** Versions 1.0 and 1.4, including Return to Danger and Ultimate Challenge, as well as the demo and both betas.
* **Wolfenstein 3D for the PC-98:** The Japanese version, with all its original Japanese text and menus.
* **Wolfenstein 3D for the Macintosh:** First Encounter and the full version with all 90 levels.
* **Wolfenstein 3D for the Super Nintendo:** The uncensored beta and the finished game (USA, Europe, and Japan).

The Macintosh and Super Nintendo versions retain their original levels, graphics, weapons, sounds, music, and gameplay rules. The PC-98 version retains its original Japanese text and menus. Settings, saves, and controls work the same way across these versions as they do in the DOS games.

## Installation

Windows 10 (version 1903) or newer is recommended. On older versions of Windows, the game may not start if its installation folder has special characters in its name.

### Windows installer

1. Download `Wolfenstein-3D-Classic-Redux-Setup.exe` from the [Releases](https://github.com/wierucha/wolfenstein-3d-classic-redux/releases) page and run it.
2. The installer automatically detects Steam installations of both games. For other versions, select the folder containing your game files, and the installer will identify the version.
3. You can choose to make the Steam Play button launch a different version of Wolfenstein 3D. The selected version replaces the one in the Steam folder, whose original files are safely backed up. Only one version can occupy a game's Steam folder at a time.
4. Launch the game through Steam or use the shortcuts created on your desktop or in the Start menu. Each version gets its own shortcuts, which are optional.

Original Macintosh floppy disk images and StuffIt archives can be used directly. The same applies to PC-98 floppy and hard disk images.

Windows may display a warning because the installer is not digitally signed. If you trust the download, select **More info**, then **Run anyway**.

To remove the port, uninstall it through Windows Settings. The uninstaller lists all installed versions, so you can remove several at once. Your original Steam files are restored automatically.

### Manual installation on Windows

Download the ZIP archive from the [Releases](https://github.com/wierucha/wolfenstein-3d-classic-redux/releases) page. It contains three folders, each with a copy of the port:

* **Wolfenstein 3D on Steam:** Copy the file into the game's `DOSBox` folder and choose **Replace**.
* **Spear of Destiny on Steam:** Copy the file into the game's `base` folder and choose **Replace**.
* **Any other version:** Copy the file into the folder containing your game and run it.

To open a Steam game's installation folder, right-click the game in Steam and select **Manage**, then **Browse local files**. To restore the original files, open the game's properties, go to **Installed Files**, and select **Verify integrity of game files**.

### Steam Deck (experimental)

1. Switch to Desktop Mode.
2. Download `Install-on-Steam-Deck.desktop` from the [Releases](https://github.com/wierucha/wolfenstein-3d-classic-redux/releases) page and double-click it. Select **Execute** or **Continue** if prompted.
3. The installer detects Steam installations of both games, including those on an SD card. For any other version, choose the folder containing your game. The installer can add these games to your Steam library.
4. Return to Gaming Mode and launch the game through Steam.

Run the installer again to update the port, add another game, or uninstall it and restore the original files.

Manual installation works the same way as on Windows. For other versions, copy the file into the folder containing your game, add it to Steam as a non-Steam game, and select a version of **Proton** under **Compatibility** in the game's properties.

If the controller buttons don't work, open the game's controller settings in Steam and select the **Gamepad With Joystick Trackpad** layout.

If the game doesn't start, open its properties in Steam, go to **Compatibility**, and select **Proton Experimental**.

To open the Steam Deck's on-screen keyboard when entering a name, press **STEAM + X**. The game also pauses automatically when the Steam Deck goes to sleep.

## Features

### Gameplay and saves

* Launches through Steam or from the desktop, with the original startup screens.
* All Spear of Destiny missions are available from a single game menu.
* Quick save and quick load, with optional autosaving at the start of each floor.
* The three most recent quick saves are kept in the list.
* Saved games can be renamed and deleted.
* The installer can import saved games from the DOS version.
* Fixes for bugs in the original games.

### Controls

* Choose between the original 1992 controls and **Modern Controls**, which enable WASD movement, mouse turning, and Shift to run.
* Xbox and PlayStation controller support, including the Steam Deck.
* Analog movement, vibration, and hot-plugging.
* Matching button prompts, with the option to select your controller type under **Controller Options**.
* Remapping for the keyboard, mouse, and controller.
* On the Steam Deck, tap menu items to select them. Use the right touchpad to turn the player as if using a mouse, with a separate speed setting. PlayStation touchpads work the same way.
* An on-screen keyboard for entering names with a controller.
* **Controller Always On** keeps the controller working while another window is active.

All controls are displayed in the game menus. Two shortcuts are worth knowing:

* In the menu, LB / L1 loads a quick save, and RB / R1 saves the game.
* During gameplay, D-pad up opens the map, while D-pad down shows or hides the counters, if enabled in **Settings**.

A PS3 controller requires [DsHidMini](https://github.com/nefarius/DsHidMini) in **SXS mode** for vibration and PlayStation button prompts. For Bluetooth support, install [BthPS3](https://github.com/nefarius/BthPS3) as well.

### Display

* Smooth movement on any display, with an option to turn it off.
* Four levels of visual detail, from the large pixels of the original games to a sharper image.
* Original 4:3 aspect ratio or widescreen.

### Audio

* Original sound effects and music for every supported version.
* Separate volume controls.
* Optional quiet music while the game is paused.
* Optional 3DO soundtrack in the Macintosh version. Place a disc image of your 3DO version in the folder containing your Macintosh game files, and the installer will add the music. You can enable or disable **3DO Music** in the settings.

### Optional features

The following options can be enabled or disabled under **Settings** in the game menu:

* Automap showing the areas you have explored (M on the keyboard, D-pad up on a controller).
* Counters for kills, secrets, and treasure.
* Easier pickups.
* Autosave.
* Music while paused.
* Wall-bump sound.
* Screen flashes in the Macintosh version, which weren't present in the original.
* Limit digitized sound playback to one sound at a time, as in the original 1992 games.

Options that aren't applicable to a particular version are hidden.

## Prototypes

The installer also detects the prototypes. Each one gets its own shortcut and retains its own rules, levels, sounds, and screens.

Supported prototypes:

* **Wolfenstein 3D:** March 12, March 14, April 13, April 16, May 14, and May 30, 1992.
* **Rise of the Triad:** September 1993, still based on the Wolfenstein 3D engine, with textured floors and ceilings.
* **Rise of the Triad:** November 1993, the first version to use its own engine.

When using a controller, press D-pad left or right to move to the previous or next level in the prototypes. This doesn't apply to the November 1993 version, which contains only one level.

### Rise of the Triad - September 1993

| Keyboard | Xbox / PlayStation | Action |
|---|---|---|
| Tab + W | D-pad left / right | Go to a map: 1-10 or 61-66 (map 61 is empty) |
| C / F | Hold Y / Triangle + D-pad up / down | Change the ceiling / floor texture |
| 7 / 8 / 9 / 0 | D-pad down | Textures on both / floor / ceiling / none |
| M / L | Hold Y / Triangle + D-pad left / right | Add a guard / dog |

### Rise of the Triad - November 1993

This version is a walkthrough of an unfinished level. It has no sound or weapons, and doors don't stop the player.

| Keyboard | Xbox / PlayStation | Action |
|---|---|---|
| Backspace | D-pad up | Show the map; zoom with `-` and `=` or the right stick |
| Enter | D-pad down | Toggle textured floors and ceilings |
| 7 / 8, `-` / `=`, 9 / 0 | - | Change the view size, width, and height |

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

## Credits and license

Wolfenstein 3D Classic Redux by [wierucha](https://github.com/wierucha).

It started out from the source code of [Intenseflow](https://github.com/fabiangreffrath/intenseflow) by Fabian Greffrath and Wolf4SDL by Moritz "Ripper" Kroll, and has since grown into a port of its own. Original game code by id Software.

Uses [SDL](https://www.libsdl.org) 3.4.22.

Macintosh archive extraction is based on [The Unarchiver](https://theunarchiver.com) by Dag Ågren (LGPL 2.1). Some menu fonts are X11 bitmap fonts by Adobe and Digital Equipment Corporation.

Licensed under GPL-2.0. See `license-gpl.txt` for details.

Not affiliated with id Software, Bethesda, Valve, Microsoft, Sony, Nintendo, Apple, or NEC.
