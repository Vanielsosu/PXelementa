#!/usr/bin/env python3
"""Generate the PXelementa application icon (512/256/128 px) in the same
slate/cream pixel style as the UI icons."""
from PIL import Image, ImageDraw

DARK = (23, 23, 28, 255)
BORDER = (58, 58, 72, 255)
CREAM = (255, 241, 232, 255)
SLATE = (139, 139, 163, 255)
GOLD = (242, 210, 138, 255)

P_GLYPH = [
    "XXXXXXXXXXXX",
    "XXXXXXXXXXXXX",
    "XXX......XXXX",
    "XXX.......XXX",
    "XXX.......XXX",
    "XXX......XXXX",
    "XXXXXXXXXXXX",
    "XXXXXXXXXX..",
    "XXX.........",
    "XXX.........",
    "XXX.........",
    "XXX.........",
]

def build(size: int) -> Image.Image:
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    radius = max(12, size // 8)
    draw.rounded_rectangle((2, 2, size - 3, size - 3), radius=radius,
                           fill=DARK, outline=BORDER, width=max(2, size // 128))
    # Pixel glyph, nearest-neighbour scaled.
    cols = max(len(row) for row in P_GLYPH)
    scale = (size * 13 // 16) // cols
    glyph_w = cols * scale
    glyph_h = len(P_GLYPH) * scale
    ox = (size - glyph_w) // 2
    oy = (size - glyph_h) // 2
    shadow = max(2, size // 64)
    for y, row in enumerate(P_GLYPH):
        for x, ch in enumerate(row):
            if ch != "X":
                continue
            left = ox + x * scale
            top = oy + y * scale
            draw.rectangle((left + shadow, top + shadow,
                            left + scale - 1 + shadow, top + scale - 1 + shadow),
                           fill=SLATE)
    for y, row in enumerate(P_GLYPH):
        for x, ch in enumerate(row):
            if ch != "X":
                continue
            left = ox + x * scale
            top = oy + y * scale
            draw.rectangle((left, top, left + scale - 1, top + scale - 1),
                           fill=CREAM)
    # Gold baseline accent, like the editor's selected tool.
    bar_h = max(4, size // 64)
    draw.rectangle((size // 4, size - size // 7,
                    size - size // 4, size - size // 7 + bar_h), fill=GOLD)
    return image

def main() -> None:
    for size in (512, 256, 128):
        path = f"icons/pxelementa-app-{size}.png"
        build(size).save(path)
        print("wrote", path)

if __name__ == "__main__":
    main()
