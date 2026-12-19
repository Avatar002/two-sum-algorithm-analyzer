#!/usr/bin/env python3
"""Generates the small PNG indicators referenced by the Qt style sheet and the application icon.
Run from the project root:  python scripts/generate_assets.py   (needs Pillow)"""
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "resources" / "icons"
OUT.mkdir(parents=True, exist_ok=True)
SS = 8  # supersampling factor


def canvas(size):
    return Image.new("RGBA", (size * SS, size * SS), (0, 0, 0, 0))


def finish(img, size, name):
    img.resize((size, size), Image.LANCZOS).save(OUT / name)


def chevron(name, color, up):
    s = 24
    img, d = canvas(s), None
    d = ImageDraw.Draw(img)
    pts = [(6, 15), (12, 9), (18, 15)] if up else [(6, 9), (12, 15), (18, 9)]
    d.line([(x * SS, y * SS) for x, y in pts], fill=color, width=int(2.6 * SS), joint="curve")
    for x, y in (pts[0], pts[-1]):  # round caps
        r = 1.3 * SS
        d.ellipse([x * SS - r, y * SS - r, x * SS + r, y * SS + r], fill=color)
    finish(img, s, name)


def check(name, color):
    s = 24
    img = canvas(s)
    d = ImageDraw.Draw(img)
    pts = [(5.5, 12.5), (10, 17), (18.5, 7.5)]
    d.line([(x * SS, y * SS) for x, y in pts], fill=color, width=int(3 * SS), joint="curve")
    for x, y in (pts[0], pts[-1]):
        r = 1.5 * SS
        d.ellipse([x * SS - r, y * SS - r, x * SS + r, y * SS + r], fill=color)
    finish(img, s, name)


def dot(name, color):
    s = 24
    img = canvas(s)
    d = ImageDraw.Draw(img)
    r = 4.2 * SS
    d.ellipse([12 * SS - r, 12 * SS - r, 12 * SS + r, 12 * SS + r], fill=color)
    finish(img, s, name)


def app_icon():
    """Simple mark: two bars (n^2 vs n) over a baseline, charcoal tile."""
    s = 256
    img = canvas(s)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([8 * SS, 8 * SS, 248 * SS, 248 * SS], radius=44 * SS, fill=(27, 30, 36, 255), outline=(58, 64, 75, 255), width=3 * SS)
    d.rounded_rectangle([58 * SS, 70 * SS, 108 * SS, 196 * SS], radius=8 * SS, fill=(229, 166, 75, 255))
    d.rounded_rectangle([148 * SS, 156 * SS, 198 * SS, 196 * SS], radius=8 * SS, fill=(69, 183, 168, 255))
    d.line([(46 * SS, 212 * SS), (210 * SS, 212 * SS)], fill=(143, 152, 166, 255), width=5 * SS)
    big = img.resize((s, s), Image.LANCZOS)
    big.save(OUT / "app.png")
    big.save(OUT / "app.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])


muted_on_dark = (154, 163, 176, 255)
muted_on_light = (102, 112, 133, 255)
chevron("chevron-down-dark.png", muted_on_dark, False)
chevron("chevron-up-dark.png", muted_on_dark, True)
chevron("chevron-down-light.png", muted_on_light, False)
chevron("chevron-up-light.png", muted_on_light, True)
check("check-darktheme.png", (11, 20, 18, 255))    # dark tick on the bright accent of the dark theme
check("check-lighttheme.png", (255, 255, 255, 255))  # white tick on the deep accent of the light theme
dot("dot-darktheme.png", (11, 20, 18, 255))
dot("dot-lighttheme.png", (255, 255, 255, 255))
app_icon()
print("assets written to", OUT)
