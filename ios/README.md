# OpenBF2142: Battlefield 2142 on iPhone and iPad

This branch (`ios-port`) builds the decompiled Battlefield 2142 as an iOS/iPadOS
app, **OpenBF2142**. It is a fork of
[yunasc/Battlefield-2142-Decomp](https://github.com/yunasc/Battlefield-2142-Decomp)
(branch `engine-fixes`), itself a fork of
[ekwoka/Battlefield-2142-Decomp](https://github.com/ekwoka/Battlefield-2142-Decomp).
All the game's code is theirs; this folder and a few `BF2142_IOS` guards are the port.

The app holds **none of the game's files**. You need your own Battlefield 2142
(1.51 with the OpenSpy patch) and copy it onto your device yourself.

## Status: phase 0 (0.1.0)

The app opens, finds the game's files and shows the main menu. Not yet in it:
sound (OpenAL Soft), the game-mode scripts (Python), movies, online login,
touch controls. Use a Bluetooth keyboard and mouse or a game controller.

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
- The window is full screen at the screen's size in points, not its Retina
  pixels; the macOS-only frame probe and the demo hook program are left out.

The app's icon (`ios/make_icons.py`) is an original drawing, not EA's artwork.
