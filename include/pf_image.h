/*
 * PXelementa - image primitives
 *
 * A canvas is a tightly packed array of RGBA pixels.  PXelementa is a
 * pixel-art editor, so the dimensions are deliberately small (16..512).
 */
#ifndef PF_IMAGE_H
#define PF_IMAGE_H

#include <stdbool.h>
#include <stdint.h>

#define PF_MAX_CANVAS 4096
#define PF_MIN_CANVAS 1

typedef struct {
    uint8_t r, g, b, a;
} PFColor;

typedef struct PFImage {
    int w;
    int h;
    PFColor *px; /* w * h pixels, row major, top-left origin */
} PFImage;

bool pf_image_size_ok(int w, int h);
PFImage *pf_image_new(int w, int h);
PFImage *pf_image_clone(const PFImage *src);
PFImage *pf_image_crop(const PFImage *src, int x, int y, int w, int h);
PFImage *pf_image_scale(const PFImage *src, int w, int h);
void pf_image_free(PFImage *img);
void pf_image_clear(PFImage *img);
void pf_image_fill(PFImage *img, PFColor c);

PFColor pf_image_get(const PFImage *img, int x, int y);
void pf_image_set(PFImage *img, int x, int y, PFColor c);

PFColor pf_color_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
bool pf_color_eq(PFColor a, PFColor b);
bool pf_color_is_transparent(PFColor c);

/* Accepts "#RGB", "#RRGGBB" and "#RRGGBBAA". */
PFColor pf_color_from_hex(const char *hex, bool *ok);
void pf_color_to_hex(PFColor c, char out[8]);
void pf_color_to_hex_alpha(PFColor c, char out[10]);

#endif /* PF_IMAGE_H */
