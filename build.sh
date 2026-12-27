#!/bin/bash
set -e

export DEVKITPRO=/opt/devkitpro
export DEVKITPPC=/opt/devkitpro/devkitPPC
export PORTLIBS_PATH=/opt/devkitpro/portlibs

echo "Building..."
make clean
make

echo "Converting to rpx..."
cp osu-wiiu osu-wiiu.rpx

echo "Staging assets into content/..."
mkdir -p content/assets/fonts content/assets/img content/assets/sounds content/assets/maps
cp -f assets/fonts/* content/assets/fonts/ 2>/dev/null || true
cp -f assets/img/* content/assets/img/ 2>/dev/null || true
cp -f assets/sounds/* content/assets/sounds/ 2>/dev/null || true
cp -f assets/maps/* content/assets/maps/ 2>/dev/null || true

echo "Creating wuhb package..."
/opt/devkitpro/tools/bin/wuhbtool osu-wiiu.rpx osu-wiiu.wuhb --content=content --name="osu! Wii U" --short-name="osu!"

echo "Done!"
echo "Outputs:"
ls -la osu-wiiu osu-wiiu.rpx osu-wiiu.wuhb
