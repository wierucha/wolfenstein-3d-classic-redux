# Wolfenstein 3D Classic Redux 1.3.0 (2027-01-02)

## New game versions

- **Macintosh:** First Encounter and the full version with all 90 levels. You can also use the 3DO soundtrack if you have the 3DO disc.
- **Super Nintendo:** The finished game (USA, Europe, and Japan) and the uncensored 1993 beta.
- **PC-98:** The Japanese version, with all its original Japanese text.
- **Spear of Destiny:** The demo and both 1992 betas.

The Macintosh and Super Nintendo versions retain their original levels, graphics, weapons, sounds, music, and gameplay rules. The PC-98 version retains its original Japanese text and menus.

## New features

- **Modern Controls:** Enable WASD movement, mouse turning, and Shift to run with a single setting. The original 1992 controls remain the default.
- **Autosave** at the start of each floor.
- **Quiet music while paused.**
- **Steam Deck support:** Tap menu items to select them and use the right touchpad to turn. PlayStation touchpads are supported too.
- **Controller Always On:** Keep playing with your controller while another window is active, for example when you stream with two screens.

All these features are optional.

## Installer

- Automatically detects all supported game versions. Just select a folder.
- Extracts disk images and archives of the Macintosh and PC-98 versions.
- Lets you use the Steam Play button to launch a different version of Wolfenstein 3D. The original game files are backed up and restored when you uninstall the port.
- Lets you choose where to install the games and which shortcuts to create.
- Can uninstall multiple game versions at once.
- Updates previous installations without deleting saved games or settings.
- **Steam Deck:** The installer now works like the Windows one, supports every version of the game, and can add them to your Steam library.

## Closer to the originals

- Early DOS versions now follow their own original rules instead of using the rules from version 1.4. Their demos work again too.
- The secret floor is accessible in versions 1.0 and 1.1, as well as in the May 1992 prototypes.
- Robert's Jukebox and the secret picture in Spear of Destiny now open reliably.

## Fixes and performance

- Wall rendering is up to three times faster at High and Maximum detail. The port now uses two processor cores, and the faster graphics chip on laptops that have two.
- Mouse turning is smooth on 60 Hz displays.
- Fixed a crash in Spear of Destiny when you opened the Sound or Control menu after Settings.
- Fixed settings in the Control menu flipping on and off while you held the A button.
- Fixed broken lines on the controller configuration screen.
- The light under a ceiling lamp no longer covers enemies.
- The map now opens and closes with **M** instead of Tab, and silver key doors are easier to spot.
- Only the pause button ends a pause.
- The game opens on the screen you last played on.
- If a game file is damaged, the game tells you which one.

# Wolfenstein 3D Classic Redux 1.2.6 (2026-12-27)

## Steam Deck (experimental)

- Added an installer for the Steam Deck. It finds the Steam versions of both games, also on an SD card, imports old saved games and can put the original back.
- Added the buttons of the Steam Deck to all prompts. A connected Xbox or PlayStation controller shows its own buttons.
- The game pauses when the Steam Deck goes to sleep or the Steam menu takes over.
- The detail matches the screen of the Steam Deck from the first start.
- Names can be typed with the keyboard of the Steam Deck (STEAM+X). The name is shown at the top, where the keyboard does not cover it.

## Other

- The game also pauses when a Windows computer goes to sleep.
- The buttons in the prompts can be chosen under Controller Options, if the automatic choice is not right.
- With more than one controller, a button on another one switches to it.
- A controller that switches itself off no longer pauses the game while you play with the keyboard.
- In the Rise of the Triad prototype of November 1993, the mouse no longer stops working after a pause.

# Wolfenstein 3D Classic Redux 1.2.5 (2026-12-26)

## New

- Added the Rise of the Triad prototype of November 1993, the first one with an engine of its own.

## Fixes

- Fixed a rare crash when a level started while a sound was still playing.
- Fixed PC speaker sounds, which lost their first notes and ended with wrong ones.
- Fixed a rare endless noise with PC speaker sounds.
- Fixed notes of the AdLib music and sounds that could get lost.
- A saved game is only replaced when the new one is complete. If it can not be written, the game says so and goes on.
- A damaged saved game or settings file no longer crashes the game.
- Fixed small errors in the memory use of the prototypes and Spear of Destiny.

## Source

- Removed the features of Wolf4SDL that were never used here: rain, snow, sky, shading and high resolution textures.

# Wolfenstein 3D Classic Redux 1.2.0 (2026-12-25)

## Spear of Destiny

- Added Spear of Destiny 1.0 and 1.4. The program plays the game it finds in its folder.
- Added Return to Danger and Ultimate Challenge. New Game asks for the mission if there is more than one, and saved games know their mission.
- The Steam version starts the mission that was chosen in Steam.
- The demos always play in the first mission, for which they were recorded. The original plays them in the levels of the other missions too.
- The demos play exactly like in the DOS version.
- The copy protection questions of version 1.0 are left out.
- Saved games of the DOS versions 1.4 and 1.0 can be imported, the mission is found by itself.

## Installer

- Finds the Steam versions of both games and asks which ones to install.
- Spear of Destiny is also installed from the Steam release of Wolfenstein 3D, which has its first mission.
- Each game has its own icon, saved games and entry in the Windows settings.

## Other

- The directional pad opens the map and shows or hides the counter, if they are on in the settings. In the prototypes it changes the level, and in the one of Rise of the Triad the textures too. Weapons are on LB and RB only.
- Walls stand out more on the map.
- The map no longer shows walls and floor behind closed doors.
- Quick saving and loading shows the disk of the original.
- The settings look like the original menus, and explain what each option does when it is on and off.
- Fixed a crash when the Gameplay settings were opened with a controller.
- Fixed a crash when going back a page in the texts, like the one at the end of an episode.
- The texts show the controller button to exit instead of ESC, and A turns one page at a time.
- F1 opens the help in the versions that have one, like in the original.
- The Steam overlay no longer stutters in the menus, texts and pauses.

# Wolfenstein 3D Classic Redux 1.1.0 (2026-12-25)

## New

- Added a Settings menu with Display, Volume and Gameplay.
- Added a map of the places the player has seen, on Tab or the right stick. Off by default.
- Added a counter of kills, secrets and treasure. Off by default.
- Added volume sliders for effects and music.
- Added switches for the wall bump sound, for easier pickups and for one digitized sound at a time.
- The startup screen comes from the program of the original game, if it is there.
- "Read This!" is in the main menu of all versions that have the text.

## Prototypes

- Added the prototypes of March 12, March 14, April 13, April 16 and May 14, 1992, with their own rules, levels, sounds and screens. The demos recorded with the one of April 13 play to the end like in the original.
- Added the Rise of the Triad prototype of September 1993, with its textured floors and ceilings and its keys.
- Added the data of the source license.
- The installer accepts the prototypes.

## Accuracy

- Movement, enemies and shots were compared with the original source again, and differences removed.
- Items are only taken like in the original, unless Easier Pickups is on. Version 1.0.0 always made it easier.

## Fixes

- The texts at the end of the episodes show the right pictures.
- Bug of the original: the kill ratio can reach 100% on the floor with the ghosts.
- Bug of the original: the flames of the fake Hitler are not slower on a fast computer.

# Wolfenstein 3D Classic Redux 1.0.0 (2026-12-24)

First release, modified from Intenseflow 2026.12.14.

## Steam

- Starts from the Steam release in place of DOSBox: finds the data in `base` and ignores the arguments of DOSBox.
- Only for Wolfenstein 3D, the data of Spear of Destiny in the Steam release is ignored.
- Added an installer that finds the game in the Steam libraries and can import the saved games of the DOS version 1.4.
- Other copies of the game work as well: the installer asks for the folder and copies the data files. The full versions 1.1 to 1.4 and the shareware versions 1.0 to 1.4 are supported, others are refused.
- Configuration, saved games and high scores are kept in `saves`.

## Controls

- Replaced the joystick code with support for Xbox and PlayStation controllers: analog movement and turning, vibration, hot-plugging, pause on disconnect.
- Added button prompts for both, they follow the device that was used last.
- Added a Controller Options screen with turn speed, dead zone, vibration, stick layout and a stick test.
- Added quick load and quick save with the bumpers in the menu. Quick saves are ordinary saved games with the time in their name. Three are kept, the next one replaces the oldest. One with a new name is kept for good.
- Saved games can be deleted (X, Square or Del) and renamed (Y, Triangle or R) in the lists.
- Added an on-screen keyboard to type names, shown if the controller was used last.
- Questions have no blinking cursor any more and show how to answer.
- The keyboard and mouse defaults match the original, Run is on the right Shift key. The two Shift keys are separate keys again.

## Display

- Added a Display menu with four levels of detail, fullscreen, widescreen and smooth motion.
- Smooth motion draws frames between the 70 steps per second of the game, the rules are not affected.
- Widescreen is off by default. It shows more at the sides, nothing is stretched.
- Fixed the sides that enemies show at higher detail than the original.

## Other

- The original demos end like in the DOS version, including the last bullet.
- Added support for the shareware version 1.0. The version of the game is recognized by the contents of its files.
- Fixed the weapons and some enemies of version 1.1, which has other sprite numbers, and the three-episode version 1.2.
- The demos of versions before 1.4 are skipped, they were recorded with other rules.
- Item pickup only follows the original strictly in demos: items directly below the player can be taken.
- The game runs without a sound device instead of quitting.
- Fixed writes outside of an array for unassigned mouse and controller buttons.
- Added the settings file `wolf3d.ini`, fullscreen is the default.
- New icon.
- Only Windows is supported.

The changes of Intenseflow up to this point follow.

# 2026.12.14 (2026-12-14)

## SDL3

- Ported from SDL2 to SDL3, tested with SDL 3.2.30. On Windows, `SDL3.dll`
  replaces `SDL2.dll`.
- Dropped the SDL2_mixer dependency. The digitized sounds, the OPL music and the
  PC speaker are now mixed directly with the same channel layout and panning as
  before.

## Packaging

- Added an AppStream metainfo file, which is installed to
  `share/metainfo`.
- Renamed the desktop file to `io.github.fabiangreffrath.intenseflow.desktop`
  and set `StartupWMClass` in it.

## Fixes

- Fixed possible distortion of the PC speaker sound when it is played together
  with loud digitized sounds.
- Mouse wheel events are ignored while the window has no focus. They used to
  generate wrong key presses.
- Fixed a crash on exit with some OpenGL drivers. The video resources are now
  destroyed and SDL is shut down before the process exits.

# 2026.11.21 (2026-11-21)

This is the first release under the new name *Intenseflow*. The last Wolf4SDL release is `20251124`.

## Rename

- Wolf4SDL is now called Intenseflow, the executable is called `intenseflow`.
- Added a new icon. It is installed as a 128x128 PNG and built into the Windows
  executable.
- The configuration file is called `intenseflow.cfg` for all games instead of
  `config.<extension>`. A file of Wolf4SDL can be renamed to use it.
- The configuration file and the saved games are stored in the directory given
  by `--configdir`. The default is the user data directory of SDL, for example
  `$HOME/.local/share/intenseflow`, or the directory of the executable on
  Windows if it is writable. Existing files of Wolf4SDL have to be moved by hand
  (e.g. from `~/.wolf4sdl`).
- The manual page, the desktop file and the icon are part of the repository
  and are installed by CMake.
- The files are sorted into `src`, `src/opl3`, `dist`, `doc` and `tools`.

## Build system

- Converted the build system from a Makefile to CMake (#43). `version.h` and
  `config.default` are gone, the remaining feature flags are CMake options.
- Silenced `-Wcast-align` errors on macOS (#44).
- Fixed some build warnings.

## Game versions and data files

- One binary runs all versions of the game (#41). The version is detected at
  runtime from the data files, `--game` chooses one explicitly.
- The `--mission` parameter implies `--game sod`.
- A suffix of the executable name like `intenseflow-sod` selects the game as
  well.
- The data files are searched in a list of directories that is built at
  startup (#45): the current directory, the XDG data directories and, on
  Windows, the directory of the executable.

## Audio

- Updated the OPL3 emulator to Nuked-OPL3-fast v1.8-fast.3.

## Fixes

- Fixed the broken HUD at the original resolution (#40).
- Fixed the placement of static objects with the info plane codes 70 to 72.
- Saved games are named after the level (`E1M1` or `MAP01`) if the name was
  left empty or already is a level name.

## Diagnostics

- Added the `--version` option.
- The startup log shows the config file, the data directory and the game
  layout.
- Improved the error message for missing data files, it lists the searched
  directories.
- `Quit()` prints errors to stderr and shows a message box if stdout is not
  a terminal. Removed the unused DOS text screen code.
