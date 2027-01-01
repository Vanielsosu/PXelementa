/*
 * PXelementa - mirror / symmetry coordinate helpers.
 *
 * Supports horizontal mirror (left-right across vertical center axis),
 * vertical mirror (top-bottom across horizontal center axis), and 4-way
 * radial mirror when both flags are active.
 */
#ifndef PF_SYMMETRY_H
#define PF_SYMMETRY_H

#include <stdbool.h>

typedef enum {
    PF_SYM_NONE       = 0,
    PF_SYM_HORIZONTAL = 1u << 0,
    PF_SYM_VERTICAL   = 1u << 1,
    PF_SYM_RADIAL     = PF_SYM_HORIZONTAL | PF_SYM_VERTICAL
} PFSymmetryMode;

/*
 * Expand a single canvas pixel (x, y) into 1..4 unique mirrored pixels
 * according to `mode` on a `w` x `h` canvas.
 *
 * Out-of-bounds inputs return 0.  Duplicate coordinates (for example, on
 * the center column of an odd-width canvas) are automatically deduplicated.
 */
int pf_symmetry_points(unsigned int mode, int w, int h, int x, int y,
                       int out_x[4], int out_y[4]);

/*
 * Parse a CLI canvas dimension spec: either "N" (square N x N) or
 * "WxH" / "WXH" (rectangular W x H), validated against pf_image_size_ok().
 */
bool pf_parse_canvas_spec(const char *spec, int *out_w, int *out_h);

#endif /* PF_SYMMETRY_H */
