/*
 * PXelementa - noise generation.
 *
 * Four algorithms:
 *   - uniform:    independent random pixels (classic static)
 *   - smooth:     coherent value noise, cell size controls blob size
 *   - voronoi:    cellular clusters around random feature points
 *   - turbulence: layered value noise for cloudy fields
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

typedef enum {
    PF_NOISE_UNIFORM = 0,
    PF_NOISE_SMOOTH = 1,
    PF_NOISE_VORONOI = 2,
    PF_NOISE_TURBULENCE = 3,
} PFNoiseAlgorithm;

/* Fill order of palette indices by weighted RGB distance to target. */
int pf_noise_nearest_colors(const PFPaletteBook *book, PFColor target, int count,
                            PFColor *out, int out_cap);

/* Generate noise in the rectangle [x0..x1] x [y0..y1].
 * density is 1..100, cell is 1..64.
 * Returns the number of pixels painted. */
int pf_noise_generate_ex(PFImage *image, int x0, int y0, int x1, int y1,
                         const PFColor *colors, int color_count, int density,
                         PFNoiseAlgorithm algorithm, int cell, uint32_t seed);

/* Backwards-compatible wrapper: smooth=true => PF_NOISE_SMOOTH,
 * smooth=false => PF_NOISE_UNIFORM. */
int pf_noise_generate(PFImage *image, int x0, int y0, int x1, int y1,
                      const PFColor *colors, int color_count, int density,
                      bool smooth, int cell, uint32_t seed);

#endif /* PF_NOISE_H */
