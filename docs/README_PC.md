# Replumbed

[![release](https://img.shields.io/github/v/release/gminustwo/replumbed?filter=v%2A&sort=semver&display_name=tag&label=release&color=orange)](https://github.com/gminustwo/replumbed/releases/latest)
[![downloads](https://img.shields.io/github/downloads/gminustwo/replumbed/total?label=downloads&color=brightgreen)](https://github.com/gminustwo/replumbed/releases)
[![Discord](https://img.shields.io/discord/1576040809227227343?label=Discord&logo=discord&logoColor=white&color=5865F2)](https://discord.gg/Rhee3R4sZH)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/rengar)

A PC port of **New Super Mario Bros.** (Nintendo DS), built on a decompilation of the game: one wide screen, up to 4K and 144
frames a second, with a controller.

The game's code is in [`decomp/`](decomp) as C++, written from the original function by function, and is compiled for the PC.
All of the game runs from it: nothing is recompiled from the ROM's machine code. The rest of the console (the second processor,
sound, the graphics hardware) comes from the [melonDS](https://github.com/melonDS-emu/melonDS) core.

**Replumbed does not include any copyrighted assets.** You need your own copy of the game: a `.nds` file of the USA version
(`A2DE`, SHA-1 `a22713711b5cd58dfbafc9688dadea66c59888ce`). Pictures, sounds and levels are read from it. Other versions of the
game don't work.

> Status: the whole game is playable on Windows and Linux (the Steam Deck too), with the minigames and Mario vs. Luigi.

Chat and news are on the [Discord server](https://discord.gg/Rhee3R4sZH) (also "Discord" at the start screen's upper right). Bugs and ideas
go to GitHub: see [Reporting a problem](#reporting-a-problem).

## Installing and updating

- **Windows** (x64): extract `replumbed-<version>-windows-x64.zip` from the [releases](https://github.com/gminustwo/replumbed/releases) into
  a folder of its own and start `replumbed.exe`.
- **Linux** (x86-64) and the **Steam Deck**: `replumbed-<version>-linux-x86_64.AppImage` from the same page, made executable.
- Or with [RecompLauncher](https://recomplauncher.com), which installs and updates it by itself and keeps what it writes in its own folder.
- The start screen asks for your ROM once. One in the program's folder is found by itself.
- **Updates come in the program.** It looks for a newer version when it starts, and "Update" at the start screen's upper right shows what is
  new, installs it and starts again. In the game it is on the settings' Quit page. The saves, settings, ROM and shortcuts stay as they are.
  "Check for updates" on the settings' Prelaunch page turns the search off; it asks GitHub for the list of releases and sends nothing else.
- **It is portable.** Saves, save states, settings, achievements, packs and logs are in the folder `user` beside the program (or beside the
  AppImage), and nothing is written anywhere else. Move or copy the whole folder, and everything comes along, a ROM in it too. It has to be a
  folder that you can write to, so not `Program Files`.

## What it does

- **One screen.** The lower screen takes the upper one's place while the game has a menu there; what else it showed is on the upper
  one: in a level the progress strip, the lives, the score, the star coins and the stored item (Select drops it), on the map the
  world's overview (Select), where the d-pad and A, or the mouse, go to another world.
- **Wide.** The view is as wide as the window, up to 21:9, in levels, on the world map, in the menus, on the title screen and in the
  intro. The camera keeps the player near its middle and stops where the level ends.
- **Smooth.** Drawn by the GPU at the window's size, with pictures between the game's 59.83 a second, up to the display's refresh rate.
- **[HD graphics](#hd-graphics)** from your own New Super Mario Bros. U Deluxe, which the program makes itself. L3 switches at once
  between them and the game's own graphics.
- **[Mods](#mods):** characters to play as, from a 3D model. Luigi can play the main game too: left and right on a file choose who
  plays it.
- **[Mario vs. Luigi and Vs. Battle](#playing-together)** with other PCs, in the same network or online.
- **All the minigames** for one player. They show both of the DS's screens, one above the other; the lower one is touched with the
  mouse, or with a pointer that the sticks or the d-pad move.
- **[Achievements](#achievements)**, with or without a RetroAchievements account.
- **8 save states, rewinding** (hold L2, up to about five minutes) and saving by itself after every level completed.
- **A HUD** arranged as New Super Mario Bros. U Deluxe's, whose parts can be moved, sized, faded and hidden one by one.
- **Discord status.** With the Discord app open on the same computer, your profile shows that you play, where ("World 1-1") and for how
  long. Only that app is told; "Discord status" on the settings' Gameplay page turns it off.
- **Settings over the game** (F1, Esc, or Back + Start), with a controller, the keyboard or the mouse; every button can be changed.

## Controls

On a controller the buttons are the DS's by place; in menus the bottom one accepts, but for Nintendo's controllers. A press counts
however short it is, and a quarter of a trigger's way is enough. The settings' Controls page changes all of it.

| | Keyboard | Controller |
|---|---|---|
| Move | Arrows | D-pad, left stick |
| A, B, X, Y | X, Z, S, A | by place |
| L, R | Q, W | LB, RB |
| Start, Select | Enter, Backspace | Start, Back |
| Settings | F1, Esc | Back + Start |
| Save a state, load it, change the slot | F5, F7, F6 | Back + RB, Back + LB |
| Rewind | hold R | hold L2 |
| HD or the game's own graphics | Shift + F1 | L3 |
| Fullscreen | F11 | |
| A mark in the log | F8 | |

## Playing together

Mario vs. Luigi, for two, and the minigames' Vs. Battle, for two to four, ask first: Local or Online. Everyone needs their own copy of
the program and of the ROM.

- **Local**: PCs in the same network find each other. In Mario vs. Luigi one player chooses Mario and waits, the other chooses Luigi. In
  Vs. Battle one starts a game and the others join. Windows may ask once whether the program may use the network.
- **Online**: who chooses Mario, or starts the game, gets a room code of six letters and digits; the others type it in, with the keyboard or
  the controller, or paste it. Rooms are private: nobody finds one without its code. The rooms are kept by a small service, which only
  brings the players together: after that the programs talk to each other through a relay, encrypted from end to end, so that nobody
  learns another player's address.
- The programs exchange only the buttons, and both play the same game from them. The delay between a press and its effect fits the
  connection. If a player leaves or the connection is lost, the game says so and goes back to the title.
- While players are connected, there are no save states and no rewinding; the settings can be opened, but the game goes on.

## HD graphics

"HD graphics" on the start screen, or "Game files", asks for the folder of New Super Mario Bros. U Deluxe: your own copy, extracted
(the folder with `Model` and `Pack` in it), or the folder of a port that has extracted it, such as
[Reluxe](https://github.com/gminustwo/reluxe). The program makes its graphics packs from it in about two minutes: enemies, coins,
blocks, pipes, the ground, the HUD and menus, and the levels' backgrounds. The game can be played meanwhile. It only reads that
folder, which isn't needed afterwards. **None of these graphics are in this repository or in a download**: every player's program makes
them from the player's own files.

- New Super Mario Bros. Wii has a few things that Deluxe doesn't: Crowbers, the springboard, the castles' keys and the cannon to
  another world. "Game files" asks for that game's folder too, your own copy, extracted (the folder with `Object` and
  `Stage` in it). It is optional: without it these few stay the DS's.
- A texture pack of New Super Mario Bros. Wii for the Dolphin emulator is optional too: its folder with pictures named `tex1_...`
  (`Load/Textures/SMN...`). The one in Dolphin's own folder is found by itself. What it has larger than Deluxe is taken from it.
- The title's logo is drawn from the DS's. A large picture of the logo (`user/logo.png`, or the one that you gave the
  program's shortcut in Steam) is used instead, if it is that logo.
- What none of them has a counterpart for stays the DS's, and so do Mario, Luigi, Peach, Bowser and Bowser Jr.
- Texture packs of your own go into `user/textures`; the settings' Video page chooses one.

[docs/graphics.md](docs/graphics.md) says what the packs hold, and how to make them, or a texture pack with an AI upscaler, by hand.

## Mods

The start screen's "Mods" page, and the one in the settings over the game, have the characters that can play in Mario's place. "Add"
makes one from a file, or the file is dropped on the start screen; the arrows beside the game's files then go through Mario, Luigi and
those there are. A character does all that Mario does and is as tall and as fast as he is; its face is in the HUD and beside the file,
its flag goes up on the castles and at the levels' middle, and a level ends with "NAME Clear" in its color. Two kinds of files work:

- **A model with bones** (`.glb`, or a `.vrm` avatar), as Blender and most other 3D programs export it, of someone with a head, two arms and
  two legs. The bones are found by their names, as Mixamo, Rigify, 3ds Max's Biped, Unreal and VRoid give them; the arms may hang down.
  Beside `NAME.glb`, `NAME_fire.glb` is how the character looks with the Fire Flower, `NAME_shell.glb` with the blue shell and
  `NAME_star.glb` while invincible. Without them it looks as always (and flashes while invincible). Sounds in place of Mario's voice are
  `NAME_jump.wav`, `NAME_triple_jump.wav`, `NAME_spin_jump.wav`, `NAME_throw.wav`, `NAME_cannon.wav`, `NAME_climb.wav`, `NAME_balance.wav`,
  `NAME_skid.wav`, `NAME_mega.wav`, `NAME_win.wav`, `NAME_burn.wav`, `NAME_eaten.wav`, `NAME_kiss.wav` and `NAME_opening.wav`: with one or
  more of them the others are silent (but the game's jump and skid stay); with none Mario's voice stays.
- **Sonic R** for the Sega Saturn, your own disc (its `.cue`, or the first track's `.bin` or `.iso`): Sonic, who is Super Sonic with the
  Fire Flower, with that game's sounds in place of Mario's voice.

A finished character is one file, `user/characters/NAME.nsmbcharacter`; those of others can be added the same way.
`python tools/characters/make_character.py ROM FILE OUT` does the same without the program. No character is part of this repository.

## Achievements

All 112 achievements of the game's [RetroAchievements](https://retroachievements.org/game/11729) set can be earned: 77 in the
Mario game, 35 in the minigames. They are listed, with the switches for them and for their pop-ups, on the settings'
Achievements page. Without an account they are kept only here, in `user/achievements.txt`.

- Logging in on that page (with the keyboard, or with a phone that reads the code on the screen, in the same network) sends
  what is earned to the account, in Casual mode only, and also what was earned before. What can't be sent waits for the next
  time. The password isn't kept, only the site's token, in `user/retroachievements.txt`; logging out deletes it.
- The game itself says when something is earned: `pc/game/Watch.cpp` looks at its objects after every frame. The set's own
  conditions are not used, so a few of the feats (a certain beach, cave or pipe) are this port's reading of their descriptions.
- The program talks to the site as `Replumbed` and nothing else.

## Building

No ROM is needed to build. **Windows**, in [MSYS2](https://www.msys2.org)'s UCRT64 shell:

```sh
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,clang,lld,cmake,ninja,python,SDL2,zlib,zstd}
tools/pc/build_netdeps.sh build/netdeps-win                # once: online play's libraries (without them it is left out)
cmake -S . -B build/host -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/host
```

`build/host/replumbed.exe` needs `SDL2.dll`, `zlib1.dll` and `libwinpthread-1.dll` beside it (from MSYS2's `ucrt64/bin`). If clang and
lld are elsewhere than in `C:/msys64/ucrt64/bin`, `NSMB_CLANG_BIN` names their folder.

The HD maker is a program of its own, in the folder `hd` beside the exe (without it the start screen doesn't offer HD graphics):
`tools/hd/build.sh WORK` packs it into `WORK/hd`, on each system for that one (on Windows with Python from python.org).

`tools/package/windows.sh` makes the release's zip from both.

**Linux** (x86-64): `tools/package/appimage.sh` builds an AppImage with all of it; its first lines say what it needs. The game's code
(`game.elf`) is the Windows build's, so save states go from one system to the other.

`replumbed --help` lists the options, among them those for tests (`--headless`, `--input`, `--shot-at`, `--test-level W-L-A`).

## Reporting a problem

Open an issue on the [Issues](https://github.com/gminustwo/replumbed/issues/new/choose) page and pick
**Bug report**: the form asks for what helps. Please check the open issues first, and report one
problem per issue. What to have at hand:

- **Replumbed's version**: in the lower right corner of the start screen. A newer one may already fix it:
  the start screen offers it.
- **What happened and where**: the level (or the map, a menu, a minigame) and the moment, whether it happens
  every time, and how to get there.
- **The session log (required)**: a bug report needs the log of the play session where the
  problem happened. Every start of Replumbed writes a new one, named by the date and time it
  started, and the newest 10 are kept. If you started Replumbed again afterwards, the newest log is from that later start:
  pick the right one by its date and time, and drag it into the issue. It's in:
  - Windows: `user\logs` next to `replumbed.exe`
  - Steam Deck / Linux: `user/logs` next to the AppImage

  It lists your PC, your settings, where you were in the game, the frame rate, and what the game was doing in a
  freeze or a crash. Your home folder is shown as `%USERPROFILE%` or `~`.
- **Your setup**: the controller (and whether Steam starts Replumbed), your display and aspect
  ratio, HD graphics, a texture pack or a character if you use one, your PC's CPU and graphics card.
- **A screenshot or a short video** for anything you can see.

Please don't attach the ROM, files of the other games, or packs made from them: they can't be shared here.

Ideas and feature requests go on
[Discussions > Feature Requests](https://github.com/gminustwo/replumbed/discussions/categories/feature-requests)
instead, where others can upvote them; if someone asked already, upvote theirs.

## How it works

- `tools/pc/build.py` compiles `decomp/src/` and `pc/game/` with clang as x86-64 code with 32-bit pointers (x32), so that the game's
  structures and pointers are the DS's, and turns every volatile access into a call: that is the hardware. The result,
  `game.elf`, is put into the exe.
- `pc/host/` takes the DS's own memory addresses in the process, loads the game there, and runs it as melonDS's ARM9 on
  stacks of its own, a turn at a time. The game's memory is the console's, so DMA and the second processor, whose program is read from
  the ROM, see it.
- `pc/game/` is what only the ARM9 can do, for the PC: interrupts, threads, caches, memory copies, overlays.
- What is different in the game for one wide screen is in its source in `#ifdef NSMB_PC` (`decomp/include/PC/View.hpp`), and
  `pc/screen/` decides after each frame what the next one is drawn for.
- A save state holds the game's stacks and pointers, so everything in `game.elf` has to be where it was. Functions named in
  `decomp/config/pc_layout.txt` may change: the build puts them behind everything else, with a jump where each was. (Not the ones that
  are running while a state is saved, from `NitroMain` to the wait for the next frame.) After any other change to the game's
  source old states are refused (the game's own saves stay good), and `tools/pc/build.py --layout` begins the file anew. Changes
  to the rest of the program don't matter.
- `boot-test` (a target of its own) runs the game without a window; given `original` it runs the ROM's program instead, to
  compare with.

To work on the game's code, see [`decomp/`](decomp): its README has the tools that compare it with the original.

## Credits

- [melonDS](https://github.com/melonDS-emu/melonDS) 1.1 (GPL-3.0-or-later) is the console around the game's code.
  `pc/melonDS-nsmb.patch` lists the changes; besides them the DSi's keys are taken out of `DSi.cpp`, `DSi_AES.cpp` and `DSi_NAND.cpp`, as
  this port runs DS games only. No BIOS is needed: melonDS has a free one by Gilead Kutnick.
- The names and addresses in `decomp/config/symbols.txt` were found by the NSMB modding community
  ([NSMB-Code-Reference](https://github.com/MammaMiaTeam/NSMB-Code-Reference)).
- [Dear ImGui](https://github.com/ocornut/imgui) (MIT) and [Inter](https://github.com/rsms/inter) (OFL 1.1) draw the start screen and the
  settings; [SDL](https://libsdl.org) (Zlib) has the window, sound and controllers; [zstd](https://github.com/facebook/zstd) (BSD) reads
  the packs.
- [rcheevos](https://github.com/RetroAchievements/rcheevos) (MIT) talks to RetroAchievements, and
  [QR Code generator](https://github.com/nayuki/QR-Code-generator) (MIT) makes the phone's code.
- Online play uses [libdatachannel](https://github.com/paullouisageneau/libdatachannel) and
  [libjuice](https://github.com/paullouisageneau/libjuice) (MPL-2.0), [usrsctp](https://github.com/sctplab/usrsctp) (BSD-3-Clause),
  [plog](https://github.com/SergiusTheBest/plog) (MIT) and [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) (Apache-2.0);
  `build_netdeps.sh` puts their license texts into `build/netdeps-win/licenses`.
- The session log is adapted from [msr2ds](https://github.com/gminustwo/msr2ds).

## License

Replumbed is released under the [GNU General Public License, version 3 or later](LICENSE). It covers the port's own code only, not the
game's: neither the decompiled source in [`decomp/`](decomp) nor the game code that a build contains in compiled form.

This repository contains no assets from the game, and we do not condone piracy: play with your own copy. New Super Mario Bros. is a
trademark of Nintendo. This project is not affiliated with or endorsed by Nintendo.
