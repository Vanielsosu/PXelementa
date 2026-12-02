#!/usr/bin/env python3
"""Generate the sample TGA art and the README work-examples gallery."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
SAMPLES = ROOT / "samples"
EXAMPLES = ROOT / "docs" / "examples"
PAL = {
    "black": (0, 0, 0), "navy": (29, 43, 83), "plum": (93, 39, 93),
    "red": (255, 0, 77), "orange": (255, 163, 0), "yellow": (255, 236, 39),
    "green": (0, 135, 81), "blue": (41, 173, 255), "lavender": (131, 118, 156),
    "pink": (255, 119, 168), "peach": (255, 204, 170), "white": (255, 241, 232),
    "darkgreen": (0, 87, 61), "darkblue": (0, 68, 115), "brown": (171, 82, 54),
    "darkgrey": (95, 87, 79),
}


def save_tga(image: Image.Image, path: Path) -> None:
    image.convert("RGBA").save(path, format="TGA")


def make_lighthouse() -> Image.Image:
    W = H = 64
    im = Image.new("RGBA", (W, H), PAL["navy"] + (255,))
    d = ImageDraw.Draw(im)
    # sky bands
    d.rectangle((0, 18, W, 30), fill=PAL["plum"] + (255,))
    d.rectangle((0, 31, W, 38), fill=PAL["darkblue"] + (255,))
    # stars
    stars = [(6, 6), (14, 12), (23, 4), (41, 7), (55, 11), (49, 3), (9, 20), (58, 23), (33, 14)]
    for x, y in stars:
        d.point((x, y), fill=PAL["white"] + (255,))
    # moon
    d.ellipse((49, 2, 58, 11), fill=PAL["white"] + (255,))
    # sea
    d.rectangle((0, 45, W, H), fill=PAL["blue"] + (255,))
    for y in range(47, H, 4):
        for x in range(2 + (y % 8), W, 9):
            d.line((x, y, x + 4, y), fill=PAL["darkblue"] + (255,))
    # island
    d.polygon([(16, 55), (24, 49), (40, 49), (48, 55), (44, 58), (20, 58)], fill=PAL["darkgreen"] + (255,))
    d.rectangle((18, 55, 45, 57), fill=PAL["green"] + (255,))
    # lighthouse base
    d.rectangle((28, 27, 37, 52), fill=PAL["white"] + (255,))
    for y in range(30, 52, 7):
        d.rectangle((28, y, 37, min(y + 3, 51)), fill=PAL["red"] + (255,))
    d.rectangle((26, 24, 39, 27), fill=PAL["darkgrey"] + (255,))
    # lantern
    d.rectangle((30, 18, 35, 24), fill=PAL["yellow"] + (255,))
    d.rectangle((32, 16, 33, 18), fill=PAL["darkgrey"] + (255,))
    d.polygon([(28, 18), (37, 18), (34, 14), (31, 14)], fill=PAL["darkgrey"] + (255,))
    # beams
    for x in (0, 1, 2, 3, 4):
        d.point((30 - x * 2, 19 + x), fill=PAL["peach"] + (255,))
        d.point((35 + x * 2, 19 + x), fill=PAL["peach"] + (255,))
    # windows and door
    d.rectangle((31, 34, 32, 35), fill=PAL["yellow"] + (255,))
    d.rectangle((31, 43, 32, 44), fill=PAL["yellow"] + (255,))
    d.rectangle((30, 48, 33, 52), fill=PAL["brown"] + (255,))
    return im


def main() -> None:
    SAMPLES.mkdir(exist_ok=True)
    EXAMPLES.mkdir(parents=True, exist_ok=True)
    make_lighthouse().save(SAMPLES / "lighthouse-64x64.tga", format="TGA")

    panels = [
        ("sunset-32x32.tga", 256, "Sunset - 32x32"),
        ("heart-16x16.tga", 256, "Heart - 16x16"),
        ("lighthouse-64x64.tga", 256, "Lighthouse - 64x64"),
    ]
    rendered = []
    for name, scale, label in panels:
        src = Image.open(SAMPLES / name).convert("RGBA")
        if name.startswith("sunset"):
            scale = 8
        elif name.startswith("heart"):
            scale = 16
        else:
            scale = 4
        tile = Image.new("RGBA", (256, 256), (23, 23, 28, 255))
        art = src.resize((src.width * scale, src.height * scale), Image.Resampling.NEAREST)
        tile.alpha_composite(art, ((256 - art.width) // 2, (256 - art.height) // 2))
        rendered.append((tile, label))

    gap, pad = 16, 12
    width = len(rendered) * 256 + (len(rendered) - 1) * gap + pad * 2
    height = 256 + 54
    gallery = Image.new("RGBA", (width, height), (23, 23, 28, 255))
    draw = ImageDraw.Draw(gallery)
    try:
        font = ImageFont.truetype("/usr/share/fonts/TTF/DejaVuSans.ttf", 16)
    except OSError:
        font = ImageFont.load_default()
    x = pad
    for tile, label in rendered:
        gallery.alpha_composite(tile, (x, pad))
        draw.text((x, pad + 256 + 10), label, fill=(186, 186, 206, 255), font=font)
        x += 256 + gap
    gallery.save(EXAMPLES / "gallery.png")
    print("wrote samples/lighthouse-64x64.tga and", EXAMPLES / "gallery.png")


if __name__ == "__main__":
    main()
