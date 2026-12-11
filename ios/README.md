# OpenBF2142: Battlefield 2142 on iPhone and iPad

This branch (`ios-port`) builds the decompiled Battlefield 2142 as an iOS/iPadOS
app, **OpenBF2142**. It is a fork of
[yunasc/Battlefield-2142-Decomp](https://github.com/yunasc/Battlefield-2142-Decomp)
(branch `engine-fixes`), itself a fork of
[ekwoka/Battlefield-2142-Decomp](https://github.com/ekwoka/Battlefield-2142-Decomp).
All the game's code is theirs; this folder and a few `BF2142_IOS` guards are the port.

The app holds **none of the game's files**. You need your own Battlefield 2142
(1.51 with the OpenSpy patch) and copy it onto your device yourself.

## Status: 0.3.0

The app opens the main menu and plays offline rounds, with sound (OpenAL
Soft), the game-mode scripts (Python 3.13: conquest's flags and tickets) and
a Bluetooth keyboard and mouse or a game controller. Not yet in it: movies,
online login, touch controls.

## Controls on iOS

- **Esc** without an Esc key: **Command-period** (iPadOS's usual Esc), or
  the controller's **Menu** button.
- **Controller:** a profile whose controls bind no controller gets the
  layout in `ios/PadControls.h` beside the keyboard's (on foot: left stick
  moves, right stick looks, RT fires, LT zooms, A jumps, B crouches, X
  reloads, Y enters vehicles, ...). In the menus and the in-game pointer
  screens the left stick moves a pointer, A clicks and B right-clicks.
- **Typing:** click (or tap) a text box to type in it; the on-screen
  keyboard comes up when no hardware keyboard is attached.

## Promotions offline

Not in the original game: in an unranked (offline) round the stats scripts'
rank checks run too, so your soldier can be promoted during the round
(`ScriptHost::setOfflineRanks`). It is on by default in the iOS app;
`--no-offline-ranks` in the options file turns it off (`--offline-ranks`
turns it on in a desktop build). Your promotion shows as a message in the
game's own words ("Congratulations, you have been promoted! (Rank: ...)")
and as the new rank icon; every promotion and award is written to the log
(`rank:` and `award:` lines). The original's HUD pop-up isn't drawn yet.
Career points are saved when a round ends, so finish rounds to keep them.

## Resolution

The game draws at the screen's size in points (an iPad Pro 10.5: 1112 ×
834). The video options also list its full pixels (2224 × 1668); choosing
that draws at full resolution, saved with the profile like any video setting.

## Installing

1. Install `OpenBF2142-<version>.ipa` with Feather or another sideloading app
   (the IPA is only ad-hoc signed).
2. Open the app once. It writes `OpenBF2142-options.txt` into its Documents
   folder and says where the game's files go.
3. Copy your `Battlefield 2142` folder into the app's Documents folder (Files
   app: *On My iPad › OpenBF2142*), so that `Battlefield 2142/mods/bf2142` is
   there. The Windows programs (`.exe`, `.dll`) aren't needed.
4. Open the app again. Everything the game prints goes to
   `openbf2142-log.txt` in Documents.

## Options

`OpenBF2142-options.txt` holds the same options as the `bf2142` command line
(see the main README), any number on a line; `{Documents}` stands for the
app's Documents folder. Delete the file to get the defaults back.

## What the port changes

- `ios/IosLaunch.cpp`: the options file, the console tables (`symbols/`, inside
  the app), the check for the game's files, the log's first lines.
- `ios/IosApp.cmake`, `ios/Info.plist.in`, `ios/build.sh`,
  `.github/workflows/ios.yml`: the app bundle and its build on GitHub's Mac
  runners (SDL3 built for iOS, the shaders as iOS Metal).
- `src/Texture/BcDecode.*` and `GpuContext::createTexture`: GPUs that can't
  sample BC (DXT) textures, such as the iPad Pro 10.5's A10X, get them decoded
  to RGBA8 when they load, at most 1024 texels a side to save memory.
- The window is full screen at the screen's size in points; full resolution
  is a video option (`ios/IosDisplay.mm`). The macOS-only frame probe and
  the demo hook program are left out.
- `ios/IosOpenAL.cpp`: the sound engine's OpenAL is OpenAL Soft, built for
  iOS and linked in (`src/Sound/SoundEngine/BfOpenAL.cpp` asks it by name).
- `ios/IosInput.*`, `ios/PadPointer.h`, `ios/PadControls.*` and a few lines
  in `src/Main/Viewer.cpp`, `src/Main/main.cpp` and
  `src/Input/SdlGameControllers.cpp` (the triggers as buttons 10 and 11, a
  stick dead zone): Esc, the controller, typing, input lines in the log.
- The previous run's log is kept as `openbf2142-log-previous.txt`.
- Python: CPython 3.13's iOS framework from
  [BeeWare's support package](https://github.com/beeware/Python-Apple-support)
  (fetched by `ios/build.sh`, checked against its SHA-256), packed into the
  app as CPython's iOS guide describes; `src/Python/ScriptHost.cpp` points
  the interpreter at the app's `python/` folder.

The app's icon (`ios/make_icons.py`) is an original drawing, not EA's artwork.
