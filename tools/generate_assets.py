#!/usr/bin/env python3
"""Generate assets for osu-wiiu: fonts, background image, hitsounds, and a sample beatmap.

Run from the project root:  python3 tools/generate_assets.py
Outputs go to assets/{fonts,img,sounds,maps}.
"""
import os
import subprocess
import math
import struct
import wave
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")
FONTS = os.path.join(ASSETS, "fonts")
IMG = os.path.join(ASSETS, "img")
SOUNDS = os.path.join(ASSETS, "sounds")
MAPS = os.path.join(ASSETS, "maps")
for d in (FONTS, IMG, SOUNDS, MAPS):
    os.makedirs(d, exist_ok=True)

# Prefer a clean, osu-like sans. Fall back to any available TTF.
CANDIDATE_REGULAR = [
    "/usr/share/fonts/google-droid-sans-fonts/DroidSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
]
CANDIDATE_BOLD = [
    "/usr/share/fonts/google-droid-sans-fonts/DroidSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
]


def _first_existing(paths):
    for p in paths:
        if os.path.exists(p):
            return p
    return None


# ---------- Fonts ----------
def install_fonts():
    regular = _first_existing(CANDIDATE_REGULAR)
    bold = _first_existing(CANDIDATE_BOLD)
    if regular:
        subprocess.run(["cp", regular, os.path.join(FONTS, "Digital-7.ttf")], check=True)
    if bold:
        subprocess.run(["cp", bold, os.path.join(FONTS, "Digital-7-Bold.ttf")], check=True)
    print("fonts:", sorted(os.listdir(FONTS)))


# ---------- Background image (1280x720) ----------
def make_background():
    from PIL import Image, ImageDraw, ImageFont
    W, H = 1280, 720
    img = Image.new("RGB", (W, H), (8, 10, 24))
    draw = ImageDraw.Draw(img)
    for y in range(H):
        t = y / H
        draw.line([(0, y), (W, y)], fill=(int(10 + 24 * t), int(14 + 12 * t), int(40 + 70 * t)))
    for x in range(0, W, 80):
        draw.line([(x, 0), (x, H)], fill=(20, 24, 48), width=1)
    for y in range(0, H, 80):
        draw.line([(0, y), (W, y)], fill=(20, 24, 48), width=1)
    import random
    random.seed(7)
    for _ in range(60):
        cx, cy = random.randint(0, W), random.randint(0, H)
        r = random.randint(6, 26)
        shade = random.randint(40, 120)
        draw.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(shade, 120, 255), width=2)
    font_path = os.path.join(FONTS, "Digital-7-Bold.ttf")
    if os.path.exists(font_path):
        font = ImageFont.truetype(font_path, 64)
        small = ImageFont.truetype(font_path, 24)
    else:
        font = small = None
    if font:
        draw.text((40, 30), "osu! Wii U", fill=(255, 255, 255), font=font)
    if small:
        draw.text((44, 112), "Wii U recreation", fill=(180, 200, 255), font=small)
    img.save(os.path.join(IMG, "background.png"))
    print("img: background.png")


# ---------- Hitsounds (short synthesized blips) ----------
def tone_wav(path, freq, ms, vol=0.5, sweep_to=None):
    sr = 44100
    n = int(sr * ms / 1000)
    with wave.open(path, "w") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(sr)
        frames = bytearray()
        for i in range(n):
            t = i / sr
            env = min(1.0, i / (0.005 * sr)) * min(1.0, (n - i) / (0.03 * sr))
            f = freq if sweep_to is None else freq + (sweep_to - freq) * (i / n)
            val = int(32767 * vol * env * math.sin(2 * math.pi * f * t))
            frames += struct.pack("<h", max(-32767, min(32767, val)))
        w.writeframes(frames)


def make_sounds():
    tone_wav(os.path.join(SOUNDS, "normalhitsound.wav"), 180, 60, 0.6)
    tone_wav(os.path.join(SOUNDS, "slidertick.wav"), 420, 40, 0.4)
    tone_wav(os.path.join(SOUNDS, "finishersound.wav"), 660, 200, 0.5)
    tone_wav(os.path.join(SOUNDS, "misssound.wav"), 110, 180, 0.4, sweep_to=60)
    print("sounds:", sorted(os.listdir(SOUNDS)))


# ---------- Sample beatmap + .osz ----------
def make_beatmap():
    osu = """osu file version 14

[Metadata]
Title: Wii U Sample
Artist: osu-wiiu
Creator: osu-wiiu
Version: easy
DiffRank: 1
Difficulty: Easy

[CircleSize]
4

[ApproachRate]
5

[OverallDifficulty]
4

[Skills]
Speed

[MaxCombo]
48

[Duration]
00:20.00

[Events]
0,0,"normalhitsound.wav",0,
200,0,"slidertick.wav",0,

[Timing]
0,400,4,0,none,,
400,400,4,0,none,,
800,400,4,0,none,,
1200,400,4,0,none,,
1600,400,4,0,none,,
2000,400,4,0,none,,
2400,400,4,0,none,,
2800,400,4,0,none,,
3200,400,4,0,none,,
3600,400,4,0,none,,
4000,400,4,0,none,,
4400,400,4,0,none,,
4800,400,4,0,none,,
5200,400,4,0,none,,
5600,400,4,0,none,,
6000,400,4,0,none,,
6400,400,4,0,none,,
6800,400,4,0,none,,
7200,400,4,0,none,,
7600,400,4,0,none,,

[HitObjects]
160,180,400,0,0,:/
320,180,400,0,0,:/
480,240,400,0,0,:/
640,300,400,0,0,:/
800,400,400,0,0,:/
960,500,400,0,0,:/
1120,560,400,0,0,:/
200,400,600,1,0,300,0,600,400,1000,400
400,400,1000,0,0,:/
600,400,1400,0,0,:/
800,400,1800,0,0,:/
"""
    osu_path = os.path.join(MAPS, "Wii U Sample.osu")
    with open(osu_path, "w") as f:
        f.write(osu)
    osz_path = os.path.join(MAPS, "Wii U Sample.osz")
    with zipfile.ZipFile(osz_path, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(osu_path, "Wii U Sample.osu")
        z.write(os.path.join(SOUNDS, "normalhitsound.wav"), "normalhitsound.wav")
    print("maps:", sorted(os.listdir(MAPS)))


if __name__ == "__main__":
    install_fonts()
    make_background()
    make_sounds()
    make_beatmap()
    print("assets generated in", ASSETS)
