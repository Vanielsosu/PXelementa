/*
 * PXelementa - noise generation.
 *
 * Two algorithms:
 *   - scatter: independent random pixels (classic static)
 *   - smooth:  coherent value noise, cell size controls blob size
 *
 * Colour selection supports the whole palette, the N palette colours
 * nearest to a target colour, or an explicit list (primary/secondary).
 */
#ifndef PF_NOISE_H
#define PF_NOISE_H

#include "pf_image.h"
#include "pf_palette.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PF_NOISE_PALETTE = 0,
    PF_NOISE_NEAREST = 1,
    PF_NOISE_EXPLICIT = 2,
} PFNoiseMode;

/* Fill order of palette indices by weighted RGB distance to target. */
int pf_noise_nearest_colors(const PFPaletteBook *book, PFColor target, int count,
                            PFColor *out, int out_cap);

/* Generate noise in the rectangle [x0..x1] x [y0..y1].
 * density is 1..100, cell is 1..64, smooth selects coherent value noise.
 * Returns the number of pixels painted. */
int pf_noise_generate(PFImage *image, int x0, int y0, int x1, int y1,
                      const PFColor *colors, int color_count, int density,
                      bool smooth, int cell, uint32_t seed);

#endif /* PF_NOISE_H */
