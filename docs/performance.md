# Performance and stress tests

PXelementa is a small editor, so the performance tests are deliberately simple,
dependency-free and reproducible on a headless machine. They exist to catch
regressions in the image, palette, TGA, PNG, noise and GUI tab paths, not to
produce benchmark marketing numbers.

Environment for the results below: 1400x900 Xvfb display, 64-bit Linux,
`-O2` C build (pure C/GTK3, no .NET runtime).

## Core benchmark — `scripts/perf.sh`

The script compiles `tests/perf_core.c` against the real C modules and runs:

- TGA round-trips on random 64x64 RGBA canvases,
- random `pf_image_set`/`pf_image_get` writes and reads (including edges),
- PNG exports decoded back through libpng,
- palette lookups over random colours,
- noise generation on random regions with all four algorithms (uniform,
  smooth, Voronoi, turbulent).

Measured run:

```text
perf_core: 96.0 ms total, 1828687 random pixels, 58194 random writes
perf_core: 24 rounds, tga roundtrip each, 5 png exports, noise each
perf_core: 20000 nearest-palette searches in 6.6 ms
OK: performance/integrity run passed
```

The benchmark validates every TGA/PNG round-trip and every palette lookup while
timing it; a mismatch fails the script.

## GUI stress test — `scripts/gui_perf.sh`

The GUI test starts the editor on a scratch Xvfb display and drives it with
`xdotool`:

- creates 20 tabs through the New Project dialog (`Ctrl+N`, Return),
- paints 40 random strokes in random positions across the canvas,
- undoes every tenth stroke,
- checks that the process is still alive, records RSS and the elapsed time,
- saves a screenshot of the many-tab layout
  (`build/gui-perf/gui-perf.png`).

Measured run:

```text
gui_perf: 20 tabs in 8897 ms (423 ms/tab)
gui_perf: 40 random strokes + 4 undos in 197 ms
gui_perf: RSS 159088 kB, screenshot build/gui-perf/gui-perf.png
ok: GUI stress test passed
```

The per-tab cost includes opening and confirming the modal dialog, not just
allocating the document, so it measures the user-visible path. The test fails if
tab creation or painting exceeds 30 seconds or if the editor exits.

## Notes

- Both scripts use a throw-away config/output directory and never touch
  `~/.config/pxelem`.
- They pick a random free X display (`GUI_DISPLAY` or a random number) to avoid
  clashing with an existing session.
- The undo/redo stack was previously able to crash when a redo snapshot was
  pushed after the stack had been cleared; this is covered by the smoke test
  and fixed. `scripts/gui_smoke.sh` includes the draw/undo regression pass.
