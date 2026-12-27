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

echo "Creating wuhb package..."
/opt/devkitpro/tools/bin/wuhbtool osu-wiiu.rpx osu-wiiu.wuhb --content=content --name="osu! Wii U" --short-name="osu!"

echo "Done!"
echo "Outputs:"
ls -la osu-wiiu osu-wiiu.rpx osu-wiiu.wuhb
