# Osu! Wii U Recreation

A recreation of osu! for the Nintendo Wii U platform using devkitpro and wiiu-sdl2.

## Structure
- src: source code
- include: headers
- assets: runtime assets
  - fonts: Digital-7.ttf / Digital-7-Bold.ttf (loaded from /mnt/sdcard/assets/fonts or ./assets/fonts)
  - img: background.png (1280x720)
  - sounds: normalhitsound/slidertick/finishersound/misssound (.wav)
  - maps: sample beatmap (.osu and .osz)
- config: configuration files
- tools/generate_assets.py: regenerates the assets above
- WiiU: platform-specific code and assets

## Regenerate assets
    python3 tools/generate_assets.py

`build.sh` copies `assets/` into `content/assets/` so the .wuhb ships with the fonts, background, hitsounds, and sample beatmap.

## Prerequisites
- devkitpro (with devkitPPC)
- wiiu-sdl2 portlib
- wut (Wii U Toolchain)

## Build (manual)
1. Ensure DEVKITPRO is set:
   ```
   export DEVKITPRO=/opt/devkitpro
   export DEVKITPPC=/opt/devkitpro/devkitPPC
   export PORTLIBS_PATH=/opt/devkitpro/portlibs
   ```

2. Build the game:
   ```
   make
   ```

3. Convert to rpx:
   ```
   cp osu-wiiu osu-wiiu.rpx
   ```

4. Create the wuhb package:
   ```
   /opt/devkitpro/tools/bin/wuhbtool osu-wiiu.rpx osu-wiiu.wuhb --content=content --name="osu! Wii U" --short-name="osu!"
   ```
## Build (Auto)
./build.sh

## Running
- Copy `osu-wiiu.wuhb` to SD card under `wiiu/apps/` or use a Wii U USB loader.

## Controls
- Arrow keys: Move
- ESC: Quit

(End of file)
