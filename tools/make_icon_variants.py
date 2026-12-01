#!/usr/bin/env python3
"""Render three candidate icon languages for PXelementa control icons."""
import importlib.util
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("mk", ROOT / "tools" / "make_icons.py")
mk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mk)
MASKS = mk.MASKS
GOLD = (242, 210, 138, 255)
CREAM = (255, 241, 232, 255)
MUTED = (139, 139, 163, 255)
INK = (23, 23, 28, 255)

VARIANTS = {
    "a": {
        "title": "A - Gold Line (current)",
        "map": {"X": GOLD, "L": CREAM, "S": MUTED, "D": INK, "R": (255, 107, 74, 255), "G": (123, 211, 137, 255)},
        "outline": False,
    },
    "b": {
        "title": "B - Warm Fill (gold body, cream detail, ink outline)",
        "map": {"X": CREAM, "L": GOLD, "S": CREAM, "D": INK, "R": CREAM, "G": GOLD},
        "outline": True,
    },
    "c": {
        "title": "C - Slate Body & Cream Accent (flat, no outline)",
        "map": {"X": CREAM, "L": MUTED, "S": MUTED, "D": INK, "R": CREAM, "G": CREAM},
        "outline": False,
    },
}

def render(mask, style):
    img = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    px = img.load()
    for y, row in enumerate(mask):
        for x, ch in enumerate(row):
            if ch in style["map"]:
                px[x, y] = style["map"][ch]
    if style["outline"]:
        opaque = {(x, y) for y in range(16) for x in range(16) if px[x, y][3]}
        for y, x in [(y, x) for y in range(16) for x in range(16)]:
            if px[x, y][3]:
                continue
            neighbours = [(x+dx, y+dy) for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)) if 0 <= x+dx < 16 and 0 <= y+dy < 16]
            if any(n in opaque for n in neighbours):
                px[x, y] = INK
    return img

def font(size):
    for path in ("/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf"):
        if Path(path).exists():
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()

def sheet(code):
    style = VARIANTS[code]
    names = sorted(MASKS)
    cols, rows, cell_w, cell_h = 6, 4, 120, 96
    img = Image.new("RGBA", (cols * cell_w, rows * cell_h + 44), (23, 23, 28, 255))
    draw = ImageDraw.Draw(img)
    draw.text((12, 10), style["title"], font=font(14), fill=(242, 210, 138, 255))
    small = font(9)
    for i, name in enumerate(names):
        cx, cy = (i % cols) * cell_w, 44 + (i // cols) * cell_h
        icon = render(MASKS[name], style).resize((64, 64), Image.NEAREST)
        img.alpha_composite(icon, (cx + (cell_w - 64) // 2, cy + 4))
        label = name
        w = draw.textlength(label, font=small)
        draw.text((cx + (cell_w - w) / 2, cy + 74), label, font=small, fill=(190, 190, 205, 255))
    return img

outdir = ROOT / "docs"
outdir.mkdir(exist_ok=True)
for code in VARIANTS:
    sheet(code).save(outdir / f"icons-variant-{code}.png")
    idir = ROOT / "variants" / f"icons-{code}"
    idir.mkdir(parents=True, exist_ok=True)
    for name, mask in MASKS.items():
        render(mask, VARIANTS[code]).save(idir / f"{name}.png")
    app_icon = render(MASKS["app"], VARIANTS[code]).resize((64, 64), Image.NEAREST)
    app_icon.save(ROOT / "variants" / f"icons-{code}" / "pxelementa-app.png")
print("wrote docs/icons-variant-a.png, -b.png, -c.png and variants/icons-{a,b,c}/")
