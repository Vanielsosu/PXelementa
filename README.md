# PXelementa

A small, focused pixel-art editor for Linux. The editor is written in C with
GTK 3; its preferences dialog is built in and writes `settings.json`, applying
changes to the running editor immediately.

![PXelementa editor](docs/screenshots/editor.png)

## Features

- **Arbitrary canvas sizes** — create any canvas from 1 x 1 up to 4096 x 4096 px
  from the New Project dialog (six presets from 16 x 16 to 256 x 256 plus custom
  width and height), or start from the CLI with `--new SIZE` / `--new WIDTHxHEIGHT`.
- **Tabs** — every open image gets its own tab with an independent undo/redo
  history (64 snapshots per image).
- **Six tools with pixel-art icons** — pencil, eraser, flood fill, colour
  picker, rectangular selection and a magic wand (smart selection), with brush
  sizes 1–8.
- **Mirror symmetry** — toggle horizontal (`H`) and vertical (`V`) mirroring
  while drawing; with both active each brush stroke and flood fill is mirrored
  four ways. Dashed cyan guide lines show the axes, and the brush preview marks
  every mirrored pixel.
- **Selections and fills** — drag a selection with `S`, click a colour region
  with the wand (`W`), fill with `Ctrl+BackSpace`, select everything with
  `Ctrl+A`, or cancel with `Esc`. The **wand** (`W`) selects the whole
  connected drawing rather than a rectangle — useful before filling, noise or
  cropping a sprite. **Fill selection by colour** opens a palette
  swatch dialog and fills the selected pixels with the chosen shade; painting,
  filling and noise all respect the selection.
- **Context menu** — right-click the canvas for undo/redo, select all, cancel
  selection, fill selection, fill selection by colour, noise, zoom and
  save/export.
- **Noise generator** — scatter palette colours over the whole canvas or the
  selection with four algorithms: uniform scatter, smooth coherent blobs,
  Voronoi cells and turbulent clouds. Colour sources: palette colours, your
  primary/secondary colour, or the N nearest colours to the current primary
  (with automatic closest-colour fallback).
- **17 colour books, 8–30 shades each** — PICO-8, Sweetie 16, DawnBringer 24,
  DawnBringer 16, Endesga 16, AAP-16, Vinik24, Nyx8, SLSO8, Arne 16,
  Steam Lords, Nanner 16, Borkfest, PXelementa 30, Sunset 20, Ocean 20 and
  Forest 24. Primary and secondary colours, plus a free colour picker.
- **Custom palettes** — create your own books (2–30 colours) in the integrated
  Settings dialog; they appear in the editor palette list on save.
- **Ten UI languages** — English, Español, 中文, हिन्दी, العربية, Português,
  Русский, 日本語, Français and Deutsch, switchable in settings.
- **Clear pixel grid** — checkerboard transparency, per-pixel grid lines,
  zoom 100 %–3200 % with `Ctrl` + mouse wheel.
- **Drag and drop** — drop a `.tga` project or a `.png` / `.jpg` / `.webp`
  image anywhere on the editor to open it. Dropped images become new pixel
  projects (alpha preserved).
- **Crop** — turn any selection into a new canvas size with `Ctrl+Shift+X`
  (also in the right-click and app menus).
- **TGA projects, PNG/JPEG/WebP export** — projects are 32-bit uncompressed
  TGA files (top-left origin, alpha preserved). The export dialog offers PNG
  (compression effort), JPEG (quality, white alpha compositing) and WebP
  (quality or lossless), with format-aware file filters. The export dialog has
  a visual crop preview with aspect presets (free, square/canvas, 4:3, 16:9),
  a 10–1600 % scale control and a hard 4096 × 4096 px limit (larger output is
  scaled down automatically).
- **Integrated native settings dialog** — a built-in C/GTK3 preferences dialog for language, canvas
  defaults, brush size, zoom, grid visibility, palette book with a live palette
  preview, custom palettes, checkerboard colours, output folder, default
  window size and every keyboard shortcut (click a shortcut row, then press
  the keys), split into General / Palettes / Shortcuts tabs. Save applies the
  new preferences to the running editor immediately.
- **Default project folder** — Save and Export dialogs open in
  `~/Documents/pxelem` (created automatically; override with
  `PXELEMENTA_OUTPUT_DIR`).
- **Pixel-art icons and app icon** — 16x16 hand-drawn PNG icons in the approved
  PXelementa slate/cream style, plus the 512/256/128 px PXelementa application
  icon, baked from `tools/make_icons.py` and `tools/make_app_icon.py`.
- **Dark, compact UI** — header bar for new/open/save/undo/redo/export/settings,
  sidebar for tools and colours, status bar with canvas size and cursor pixel.

## Work examples

![Pixel art made in PXelementa](docs/examples/gallery.png)

Sample projects live in [`samples/`](samples/): `sunset-32x32.tga`,
`heart-16x16.tga` and `lighthouse-64x64.tga`.

## Screenshots

![Right-click menu with crop and colour fill](docs/screenshots/context-menu.png)

![Export options for PNG, JPEG and WebP](docs/screenshots/export-options.png)

![Noise generator with four algorithms](docs/screenshots/noise-dialog.png)


## Requirements

- Linux with GTK 3, libpng, libjpeg and libwebp development headers
- a C11 compiler (`gcc`)
- optional for the GUI smoke test: `Xvfb`, `xdotool`, `ffmpeg`

Arch Linux:

```sh
sudo pacman -S gtk3 libpng libjpeg-turbo libwebp
```

Debian/Ubuntu:

```sh
sudo apt install build-essential libgtk-3-dev libpng-dev libjpeg-dev libwebp-dev
```

## Build

```sh
./build.sh                 # builds the C editor (with integrated settings dialog)
```

Output:

```text
build/pxelementa                    # the editor
```

## Run

```sh
./build/pxelementa                  # empty workspace with welcome page
./build/pxelementa --new 64         # start with a 64 x 64 canvas
./build/pxelementa --new 128x96     # start with a 128 x 96 canvas
./build/pxelementa --open art.tga   # open an existing project
```

## Install as AppImage

A release AppImage is built with:

```sh
./packaging/build-appimage.sh
# build/PXelementa-x86_64.AppImage
```

The AppImage needs the system GTK 3 and libpng libraries. Make it executable
and run it directly:

```sh
chmod +x PXelementa-x86_64.AppImage
./PXelementa-x86_64.AppImage
```

Open the settings dialog from the editor's **Settings** header button (or with
`Ctrl+,`) or from the application menu directly.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `B` / `E` / `G` / `I` | pencil / eraser / fill (paint bucket) / picker |
| `S` | rectangular selection |
| `W` | magic wand (smart selection by colour) |
| `H` / `V` | toggle horizontal / vertical mirror symmetry |
| `Ctrl+A` / `Esc` | select all / cancel selection |
| `Ctrl+BackSpace` | fill the current selection with the primary colour |
| `Ctrl+Shift+N` | generate noise |
| `1` – `8` | brush size |
| `#` | toggle the pixel grid |
| `Ctrl+N` | new project |
| `Ctrl+O` | open TGA project |
| `Ctrl+S` | save |
| `Ctrl+Shift+S` | save as |
| `Ctrl+E` | export PNG |
| `Ctrl+Z` / `Ctrl+Shift+Z` or `Ctrl+Y` | undo / redo |
| `Ctrl++` / `Ctrl+-` | zoom in / out |
| `Ctrl+,` | settings |
| `Ctrl+W` | close tab |
| `Ctrl+Q` | quit (asks about unsaved tabs) |

All of these accelerators are editable in **Settings → Shortcuts**; Save
applies the new bindings to the running editor immediately.

Mouse: the left button paints with the primary colour; the right button opens
the canvas context menu. `Ctrl` + mouse wheel zooms. Right-clicking a palette
swatch picks the secondary colour. Drag with the Select tool to mark a
rectangle; the dashed gold outline stays until you cancel the selection with
`Esc`, fill it, or start a new one. The magic wand selects the contiguous
region of exactly matching colours under the pointer.

## Project format

Projects are saved as 32-bit true-colour **TGA** images with an alpha channel
and a top-left origin. The loader also accepts 24/32-bit uncompressed and RLE
(type 2 and type 10) TGA files with any origin, so images from other tools can
be imported. PNG export always writes 32-bit RGBA and preserves transparency.

## Settings and configuration

The editor reads and writes one small JSON file:

- `$PXELEMENTA_CONFIG` if set (full path to the file), otherwise
- `$XDG_CONFIG_HOME/pxelem/settings.json`, otherwise
- `~/.config/pxelem/settings.json`.

The Settings dialog uses the same lookup rules, so it always edits the active
configuration.

```json
{
  "default_grid": 32,
  "default_brush": 1,
  "zoom": 8,
  "show_grid": true,
  "palette_book": "PICO-8",
  "checker_light": "#3A3A40",
  "checker_dark": "#242429",
  "window_width": 1180,
  "window_height": 760,
  "language": "en",
  "custom_palettes": "Mine=#FF0000,#00FF00,#0000FF",
  "hotkeys": "new=Ctrl+N;open=Ctrl+O;save=Ctrl+S;save-as=Ctrl+Shift+S;export=Ctrl+E;undo=Ctrl+Z;redo=Ctrl+Shift+Z;zoom-in=Ctrl+plus;zoom-out=Ctrl+minus;select-all=Ctrl+A;select-none=Ctrl+Shift+A;fill-selection=Ctrl+BackSpace;crop=Ctrl+Shift+X;noise=Ctrl+Shift+N;settings=Ctrl+comma;close-tab=Ctrl+W;quit=Ctrl+Q"
}
```

`default_grid` is one of 16/32/64, `default_brush` 1–8, `zoom` 1–32 (multiplier,
e.g. 8 = 800 %), `language` one of `en es zh hi ar pt ru ja fr de`.
`custom_palettes` uses the compact `Name=#RRGGBB,#RRGGBB;Name2=...` encoding;
the `hotkeys` string stores `action=Accelerator` pairs separated by `;`.
Palette, language, checkerboard, zoom, grid, window size and hotkeys are applied
to the running editor as soon as the Settings dialog is saved. The editor also
writes the last window size to this file on exit.

## Samples

The `samples/` folder contains three small projects in the TGA format:

- `samples/sunset-32x32.tga` — a 32 x 32 PICO-8-palette sunset
- `samples/heart-16x16.tga` — a 16 x 16 heart icon
- `samples/lighthouse-64x64.tga` — a 64 x 64 night lighthouse scene

Open them with `./build/pxelementa --open samples/sunset-32x32.tga`.

## Development

```sh
scripts/test.sh      # core library tests (image, palette, TGA, PNG, config, hotkeys, noise, symmetry, canvas sizes)
scripts/gui_smoke.sh # headless end-to-end UI test (Xvfb + xdotool + ffmpeg)
scripts/perf.sh      # C core benchmark: random pixels/writes, TGA round-trips, PNG, noise
scripts/gui_perf.sh  # GUI stress: many tabs, random strokes/undos, RSS and screenshot
```

`scripts/gui_smoke.sh` opens a canvas, paints a stroke, saves a TGA, exports a
PNG into a scratch output folder and writes screenshots into
`docs/screenshots/`. See [docs/performance.md](docs/performance.md) for the
measured numbers and how the stress scripts work.

Layout:

```text
include/   C headers (pf_image, pf_palette, pf_tga, pf_png, pf_config,
           pf_i18n, pf_noise, pf_export, pf_hotkeys, pf_document, pf_canvas,
           pf_symmetry, pf_settings, pf_ui, pf_app)
src/       C implementation and the GTK editor entry point
tests/     dependency-free C test binary
scripts/   test and headless GUI smoke-test scripts
samples/   sample TGA projects
icons/     16x16 pixel-art UI icons and 512/256/128 app icons (generated)
packaging/ AppImage recipe (AppRun, .desktop file, build script)
docs/      screenshots, work-example gallery and icon contact sheets
tools/     icon and example generators
```

The editor keeps one `PFDocument` per tab: an RGBA `PFImage`, an optional file
path, a dirty flag and undo/redo image snapshots. `PFCanvas` is a custom
`GtkDrawingArea` that maps pointer coordinates to pixels, draws the checkerboard,
grid and brush footprint, and applies strokes/flood fill to the active document.
The settings dialog runs in-process and calls `pf_app_apply_config()` on Save,
so changes take effect without restarting.

## Built with

Created in DSH by DeepSeek-V4.1-Flash. Use at your own risk.

The editor was built with GNU C11, GTK 3, libpng, libjpeg, libwebp, and the
AppImage tooling. See [LICENSE](LICENSE) (MIT).

## Limitations

This is a deliberately simple editor: no layers, animation, onion skinning or
tile maps. Canvases up to 4096 x 4096 are supported, and the UI is tuned for
the small pixel-art workflow.
