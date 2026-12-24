<img src="images/logo.png" alt="" width="120">

# Atelier Minecraft PS4

**English** · [Français](README.fr.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [العربية](README.ar.md) · [Deutsch](README.de.md) · [Español](README.es.md)

Minecraft Java Edition running entirely on a PS4, as homebrew. You don't need a computer to play.

A project by Jems - L'Archiviste, under the GPL-2.0 license or later.

![Launcher home screen](images/launcher-accueil.png)

## What it is

The game and the launcher run on the console:

- a launcher written in C, used with the controller;
- a Java virtual machine with just-in-time compilation (Java 8, 17, 21 and 25);
- a translation from OpenGL to the PS4 graphics chip;
- the Mesa driver, used by default from Minecraft 1.21.2 onward, and as a fallback when a shader is rejected.

The package (PKG) contains no Minecraft files. The launcher downloads them from Mojang.

## What works

- Create, launch and delete instances, shown as a grid or a carousel.
- Pick the Minecraft version and the mod loader.
- Search for and install mods, shaders, resource packs and modpacks from Modrinth.
- Update, turn off or remove a mod.
- Check an instance's mods (missing dependencies, duplicates, wrong version) and repair what can be repaired.
- Play with the controller, with sound.
- Resume an interrupted download where it stopped.
- See the disk space used and clean up, without touching worlds or mods.
- After a crash, prepare a report to share: a link and a QR code, or a copy on a USB drive. Nothing is sent without your consent.
- Turn on the GnmScale plugin for the game, if you installed it yourself. Compatibility with this launcher has not been verified.

## Two-player split screen (Minecraft 1.8.9, with or without Forge)

Just like in Bedrock Edition:

1. Player 1 starts the game and plays in full screen.
2. Once their world is loaded, player 2 turns on their controller and presses OPTIONS (Start).
3. The PS4 asks them to choose their account.
4. The screen splits in two and player 2 enters the world, without going through the menus.

The sound comes from player 1. Player 2 starts with a shorter render distance. No server or second account is needed: everything stays inside the console. Player 2 can leave through their menu and come back at any time; player 1 then gets the whole screen back.

You need two controllers and two users signed in on the PS4. The setting is in the instance options: on by default in Vanilla, and you turn it on yourself with Forge, because the mods are then loaded twice.

## Typing without a keyboard

You don't need a keyboard. The PS4 keyboard opens by itself when you click on a text field: world name, server address, search, anvil. It also opens with the chat and with signs.

| In game | Action |
|---|---|
| Touchpad (click) | Write in the chat |
| D-pad right | Write a command: the "/" is already there |

In a menu, clicking the touchpad opens the keyboard at any time, for example to write in a book. If the console refuses to open its own, a keyboard drawn by the game takes its place.

<!-- A CONFIRMER -->
## Launcher updates

The launcher looks for new versions in this repository's "Releases". It checks every time it opens. With the "Install automatically" setting, on by default, it downloads the update, then restarts by itself when nobody is touching the controller. Without this setting, it asks first. If a version doesn't start, the old one comes back. Every update is signed, and the launcher checks the signature.

## Screenshots

| Choosing the version | Choosing the loader |
|---|---|
| ![Versions](images/launcher-versions.png) | ![Loaders](images/launcher-chargeurs.png) |

| Installed mods | Mod check |
|---|---|
| ![Installed mods](images/launcher-mods.png) | ![Check](images/launcher-verification.png) |

| Crash report | Storage |
|---|---|
| ![Crash report](images/launcher-rapport.png) | ![Storage](images/launcher-stockage.png) |

| Minecraft 1.8.9 | Minecraft 1.21.1 with Fabric |
|---|---|
| ![Game 1.8.9](images/jeu-1.8.9.png) | ![Game 1.21.1](images/jeu-1.21.1-fabric.png) |

The launcher screenshots were taken on a computer, with example instances.

## Installation

You need:

- a PS4 with GoldHEN;
- a network connection on the console.

The consoles tested use system software 11.00 and 14.00.

1. Download the PKG from this repository's "Releases" page.
2. Copy it to a USB drive, or into `/data/pkg` on the console.
3. Install it with the GoldHEN Package Installer.
4. Launch "Atelier Minecraft PS4".

## First use

1. Choose "New instance".
2. Choose the Minecraft version.
3. Choose a mod loader, or "Vanilla".
4. Choose "Play".

The first time you launch a version, the launcher downloads the game, the libraries, the sounds and the textures. This takes a while. Recent versions of Forge and NeoForge also build their files at this point.

The game starts in single player under the local name "Joueur". Lighter graphics settings are applied only once per instance. You can change them afterwards.

Instances use the Prism Launcher format. The launcher's data is in `/data/mcps4` on the console.

## Launcher controls

| Screen | Controls |
|---|---|
| Home | Cross: play. Triangle: search by name. Square: options and mods. L2: new instance. R2: modpacks. L1 and R1: page. OPTIONS: settings. |
| Lists | Up and down: move. Cross: select. Circle: back. L1 and R1: jump. |
| Modrinth catalog | Cross: view. Triangle: search. Square: installed. L1 and R1: page. L2 and R2: tab (mods, shaders, resource packs, modpacks, check). Left and right: category. OPTIONS: sort. |
| Mod page | Cross: install. Square: remove. L1 and R1: tab. L2 and R2: scroll. Triangle: enlarge an image. |
| Installed | Cross: turn off or back on. Triangle: mod page. Square: update. OPTIONS: update all. R1: remove. |
| Launcher keyboard | Cross: type. Square: delete. Triangle: search. Circle: close. |

## In-game controls

The game receives the controller as a keyboard and a mouse.

| In game | Action |
|---|---|
| Left stick | Move |
| Right stick | Look around |
| Cross | Jump |
| R2 | Hit, break |
| L2 | Use, place |
| L1 and R1 | Change item in the hotbar |
| Triangle or Square | Inventory |
| Circle | Drop the item |
| L3 | Sprint |
| R3 | Sneak (on and off) |
| D-pad up | Change view |
| D-pad left | Player list |
| D-pad down | Pick the targeted block |
| D-pad right | Command ("/") |
| Touchpad (click) | Chat |
| OPTIONS | Pause |

| In menus | Action |
|---|---|
| Left stick | Move the pointer |
| D-pad | Move one slot |
| Cross | Left click |
| Square | Right click |
| Triangle | Move an item in one go |
| L1, R1 or right stick | Scroll |
| Touchpad (click) | Open the keyboard |
| Circle or OPTIONS | Close |

## Versions and loaders

Versions played on console: 1.7.10, 1.8.9, 1.12.2, 1.14.4, 1.15.2, 1.16.5, 1.17.1, 1.18.2, 1.19.4, 1.20.1, 1.20.4, 1.20.6, 1.21.1, 1.21.4, 1.21.11 and 26.1.2.

The launcher offers other release versions, marked as not tried.

| Loader | Note |
|---|---|
| Forge | Not offered for 1.13.x |
| NeoForge | Recent versions |
| Fabric | Legacy Fabric before 1.14, Fabric from 1.14 onward |
| Quilt | From 1.14 onward |
| Vanilla | The original game, without mods |

A version being "played" doesn't mean that all its loaders work. Test details:

| Version | Loader | Verdict | ms per frame |
|---|---|---|---|
| 1.21.1 | fabric | Good | 37.3 |
| 1.21.1 | neoforge | Fair | 50.6 |
| 1.21.1 | forge | Fair | 41.5 |
| 1.21.11 | fabric | Good | 37.4 |
| 1.21.11 | neoforge | Fair | 50.9 |
| 1.20.1 | quilt | Good | 25.4 |
| 1.20.1 | fabric | Excellent | 24.1 |
| 1.20.1 | forge | Good | 31.7 |
| 1.20.1 | neoforge | Fair | 55.2 |
| 1.20.4 | neoforge | Excellent | 22.8 |
| 1.20.6 | fabric | Fair | 60.9 |
| 1.8.9 | forge | Excellent | 16.8 |
| 1.12.2 | forge | Excellent | 17.6 |
| 1.12.2 | Vanilla | Excellent | 16.9 |
| 1.7.10 | forge | Fair | 51.2 |
| 1.7.10 | Vanilla | Excellent | 20.5 |
| 1.8.9 | Vanilla | Good | 33.4 |
| 1.8.9 | fabric | Excellent | 17.3 |
| 1.16.5 | Vanilla | Good | 31.5 |
| 1.16.5 | forge | Good | 26.7 |
| 1.16.5 | fabric | Excellent | 21.5 |
| 1.16.5 | quilt | Excellent | 18.1 |
| 1.14.4 | Vanilla | Excellent | 20.5 |
| 1.14.4 | forge | Excellent | 22.3 |
| 1.15.2 | Vanilla | Excellent | 19.6 |
| 1.15.2 | forge | Excellent | 23.4 |
| 1.17.1 | Vanilla | Excellent | 24.1 |
| 1.18.2 | Vanilla | Excellent | 21.8 |
| 1.19.4 | Vanilla | Excellent | 20.0 |
| 1.20.1 | Vanilla | Excellent | 21.2 |
| 1.20.4 | Vanilla | Fair | 52.9 |
| 1.20.6 | Vanilla | Fair | 44.1 |
| 1.21.1 | Vanilla | Fair | 55.4 |
| 1.21.4 | Vanilla | Good | 39.0 |
| 1.21.11 | Vanilla | Fair | 79.9 |
| 26.1.2 | Vanilla | Good | 32.0 |

Measurements made on 24 December 2026 on two PS4 consoles (system software 11.00 and 14.00): a new game for each test, average time per frame while turning the camera, just after arriving in the world. Excellent: 40 frames per second or more. Good: 25 or more. Fair: below that. A version missing from the table has not been measured.

## Test hardware

| Platform | Software | Disk |
|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Emulator, on PC | |
| PS4 Fat | 11.00 with GoldHEN | Hard drive, 500 GB |
| PS4 Slim | 14.00 with GoldHEN | 5400 rpm hard drive, 250 GB |

The PS4 Pro has never been tried.

## Known limits

- Sign-in with a Microsoft account is written but not open yet: it is waiting for Mojang's authorization. So the game is single player only, with a local name.
- Split screen is limited to two players and to Minecraft 1.8.9.
- No CurseForge.
- Shaders: they require OptiFine, Iris or Oculus. None has been tried on PS4, and Iris and Oculus will probably not work.
- An installed shader or resource pack is then selected in the game options.
- Minecraft 1.14.4 and 1.15.2: the glowing outline of entities is missing.
- The very first launch with Forge can stop during installation. If so, launch the instance again.
- Sodium and Embeddium require OpenGL 4.5 and are not supported.
- Minecraft 26.2 and later versions have never been tried.
- Large modpacks have not been tried yet.
- Some combinations of version and loader don't start.
- The first launch requires the network.

## Remote access

The published version contains no SSH server and no access key.

An SSH server exists in the Debug version, built without `PUBLIC=1`. The "Version Debug" setting only appears in the settings if you have built this version and placed it yourself in `/data/mcps4/debug/` (script `ps4/debug.sh`). The server only starts if that version is running, or if the file `/data/mcps4/ssh.actif` exists, and it only accepts the local network and the public key built in at compile time. This variant is for development and is not distributed: wolfSSL and wolfSSH (GPL-3.0) cannot be linked with HotSpot (GPL-2.0 only).

## Code layout

Paths are given from the `jvm/` folder.

| Folder | Contents |
|---|---|
| `ps4/licences/` | Licenses of third-party components |
| `ps4/lanceur/` | Launcher: screen, downloads, instances, Modrinth |
| `ps4/hotspot*/` | Port of HotSpot (Java 8, 17, 21, 25) to the PS4 |
| `ps4/gfx/`, `ps4/gl/` | Drawing on the graphics chip and fixed-function OpenGL |
| `ps4/glsl/` | GLSL shader translator |
| `ps4/mesa/` | Building and linking the Mesa driver |
| `ps4/lwjgl3/`, `ps4/java_lwjgl*/` | Window, controller, sound and OpenGL as seen by LWJGL |
| `ps4/son/` | Audio mixer |
| `ps4/ssh/`, `ps4/payload/` | Program commands and development access |
| `ps4/java_forge/`, `ps4/java_fabric/` | Lightening tweaks for Minecraft 1.8.9 |
| `jamvm/` | JamVM patches, the first engine tried |
| `src/`, `launcher_ps4/` | First interpreter prototype |
| `tests/` | Tests on PC, emulator and console |

## Building, in broad strokes

Building is done on Linux. It is not automated from start to finish.

Third-party sources and tools are not in the repository. The scripts expect them in `tools/`: OpenOrbis toolchain, LLVM, Temurin JDK 8, 17, 21 and 25, OpenJDK sources from the BSD port, Mbed TLS 3.6, TweetNaCl, libwebp, stb, LWJGL, Mesa. The test variant also needs wolfSSL, wolfSSH and your own SSH public key (see `ps4/build_ps4.sh`).

1. `ps4/mesa/construire.sh`: Mesa driver.
2. `PUBLIC=1 MOTEUR=hotspot ps4/build_ps4.sh`, then `hotspot17`, `hotspot21` and `hotspot25`.
3. `ps4/jre17.sh`, `ps4/jre21.sh` and `ps4/jre25.sh`: reduced Java classes.
4. `ps4/lanceur/jars.sh`: the launcher's Java files.
5. `PUBLIC=1 ps4/build_pkg.sh`: the PKG, in `build/public/`.

## Credits

This project rests on the work of many people. Three other teams have also brought Minecraft Java to the PS4: thanks to [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher), [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) and Roberix Launcher (Minu Studios). The full list is in [CREDITS.md](CREDITS.md).

## License

The code of this project is distributed under the GPL-2.0 license or, at your option, any later version (SPDX: `GPL-2.0-or-later`). The built programs contain HotSpot: they are distributed under GPL-2.0. Third-party components keep their own licenses, listed in [CREDITS.md](CREDITS.md). The license texts and the source addresses are in [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Disclaimer

This project is not affiliated with, approved or supported by Mojang, Microsoft or Sony. Minecraft is a trademark of Mojang and Microsoft. PlayStation, PS4 and DualShock are trademarks of Sony.

The project provides no game files. The software is provided without warranty. Using a modified console is your own responsibility.
