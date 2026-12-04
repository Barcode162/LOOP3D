#!/usr/bin/env python3
"""The desktop app's icons, made from the J Production loop mark (web/hub/images/loop_mark.jpg,
concept art made with Google Gemini for J Production; docs/HUB.md).

    python3 tools/app_icons.py        writes web/app/icon-*.png (needs Pillow; run once when the mark changes)

  icon-512.png, icon-192.png    "any": the mark in a rounded square with clear corners, inset like a desktop
                                app icon (macOS draws app icons at about 80% of their square)
  icon-maskable-512.png         "maskable": the mark to every edge; the computer cuts its own shape from it
  icon-180.png                  for Safari's Add to Dock and the iPhone's home screen (they round it themselves)
"""
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
MARK = ROOT / "web/hub/images/loop_mark.jpg"
OUT = ROOT / "web/app"


def mark(side, crop):
    """The mark at side x side pixels, its middle `crop` part only (the loop fills more of the icon)."""
    m = Image.open(MARK).convert("RGB")
    n = m.width
    cut = round(n * (1 - crop) / 2)
    return m.crop((cut, cut, n - cut, n - cut)).resize((side, side), Image.LANCZOS)


def rounded(size):
    """The mark in a rounded square: 80% of the icon, corners 22.5% of the square, a faint rim so it shows
    on a dark Dock or taskbar."""
    big = size * 4                      # drawn four times larger, then shrunk: smooth edges
    side = round(big * 0.80)
    pad = (big - side) // 2
    radius = round(side * 0.225)
    box = (pad, pad, pad + side - 1, pad + side - 1)
    canvas = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    mask = Image.new("L", (big, big), 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, radius, fill=255)
    layer = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    layer.paste(mark(side, 0.80), (pad, pad))
    canvas.paste(layer, (0, 0), mask)
    rim = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    ImageDraw.Draw(rim).rounded_rectangle(box, radius, outline=(127, 178, 255, 46), width=max(2, big // 256))
    canvas = Image.alpha_composite(canvas, rim)
    return canvas.resize((size, size), Image.LANCZOS)


def full(size):
    return mark(size, 0.90)                  # the loop stays inside the middle circle a computer may cut


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    rounded(512).save(OUT / "icon-512.png", optimize=True)
    rounded(192).save(OUT / "icon-192.png", optimize=True)
    full(512).save(OUT / "icon-maskable-512.png", optimize=True)
    full(180).save(OUT / "icon-180.png", optimize=True)
    for p in sorted(OUT.glob("icon-*.png")):
        print(f"{p.relative_to(ROOT)}  {p.stat().st_size // 1024} KB")


if __name__ == "__main__":
    main()
