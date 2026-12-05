#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Generates the app icons from packaging/logo.png.

The logo is a rounded tile on a solid background. This finds the tile, cuts
it out with an anti-aliased rounded-corner mask (transparent outside), centres
it on a square canvas and writes:

  packaging/icon-512.png            JUCE ICON_BIG (window icon, Windows .ico)
  packaging/icon-256.png            JUCE ICON_SMALL
  packaging/linux/icons/<N>.png     hicolor theme icons for the .desktop entry

Run again after replacing packaging/logo.png:  python3 scripts/make-icons.py
Needs Pillow (pip install pillow).
"""
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "packaging" / "logo.png"
LINUX_SIZES = [16, 24, 32, 48, 64, 128, 256, 512]
THRESHOLD = 6       # colour distance from the background that counts as "tile"
SUPERSAMPLE = 4     # mask is drawn larger and scaled down for smooth corners


def find_tile(img):
    """Bounding box of everything that differs from the corner background colour."""
    rgb = img.convert("RGB")
    background = Image.new("RGB", rgb.size, rgb.getpixel((2, 2)))
    # Largest per-channel difference: the tile's dark edges differ mostly in blue,
    # which a luminance conversion would almost ignore.
    r, g, b = ImageChops.difference(rgb, background).split()
    diff = ImageChops.lighter(ImageChops.lighter(r, g), b)
    mask = diff.point(lambda v: 255 if v > THRESHOLD else 0)
    return mask, mask.getbbox()


def corner_radius(mask, box):
    """Measures how far the top edge's first tile pixel is inset from the left edge."""
    left, top, right, _ = box
    row = top + 1
    for x in range(left, right):
        if mask.getpixel((x, row)):
            inset = x - left
            break
    else:
        return 0
    # For a circular corner of radius r, the inset one pixel below the top is
    # r - sqrt(r^2 - (r-1)^2) ~= r - sqrt(2r); solve numerically.
    best = 0
    for r in range(1, (right - left) // 2):
        if r - (r * r - (r - 1) ** 2) ** 0.5 <= inset:
            best = r
    return best


def main():
    logo = Image.open(SOURCE).convert("RGBA")
    mask, box = find_tile(logo)
    radius = corner_radius(mask, box)
    left, top, right, bottom = box
    w, h = right - left, bottom - top
    print(f"tile {w}x{h} at ({left},{top}), corner radius ~{radius}px")

    # Anti-aliased rounded-rectangle alpha mask.
    big = Image.new("L", (w * SUPERSAMPLE, h * SUPERSAMPLE), 0)
    ImageDraw.Draw(big).rounded_rectangle(
        (0, 0, w * SUPERSAMPLE - 1, h * SUPERSAMPLE - 1), radius=radius * SUPERSAMPLE, fill=255)
    alpha = big.resize((w, h), Image.LANCZOS)

    tile = logo.crop(box)
    tile.putalpha(alpha)

    # Square canvas with a small margin, like other app icons.
    side = int(max(w, h) / 0.92)
    canvas = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    canvas.paste(tile, ((side - w) // 2, (side - h) // 2), tile)

    def save(size, path):
        path.parent.mkdir(parents=True, exist_ok=True)
        canvas.resize((size, size), Image.LANCZOS).save(path, optimize=True)
        print("wrote", path.relative_to(ROOT))

    save(512, ROOT / "packaging" / "icon-512.png")
    save(256, ROOT / "packaging" / "icon-256.png")
    for size in LINUX_SIZES:
        save(size, ROOT / "packaging" / "linux" / "icons" / f"{size}.png")


if __name__ == "__main__":
    main()
