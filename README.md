# Osu! Wii U Recreation

A recreation of osu! for the Nintendo Wii U platform using devkitpro and wiiu-sdl2.

## Structure
- src: source code
- assets: images, sounds
- config: configuration files
- WiiU: platform-specific code and assets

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
