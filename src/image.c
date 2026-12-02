#include "pf_image.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool pf_image_size_ok(int w, int h) {
    return w >= PF_MIN_CANVAS && h >= PF_MIN_CANVAS && w <= PF_MAX_CANVAS &&
           h <= PF_MAX_CANVAS;
}

PFImage *pf_image_new(int w, int h) {
    if (!pf_image_size_ok(w, h)) {
        return NULL;
    }
    PFImage *img = (PFImage *)calloc(1, sizeof(PFImage));
    if (!img) {
        return NULL;
    }
    img->px = (PFColor *)calloc((size_t)w * (size_t)h, sizeof(PFColor));
    if (!img->px) {
        free(img);
        return NULL;
    }
    img->w = w;
    img->h = h;
    return img;
}

PFImage *pf_image_clone(const PFImage *src) {
    if (!src) {
        return NULL;
    }
    PFImage *copy = pf_image_new(src->w, src->h);
    if (!copy) {
        return NULL;
    }
    memcpy(copy->px, src->px, sizeof(PFColor) * (size_t)src->w * (size_t)src->h);
    return copy;
}

PFImage *pf_image_scale(const PFImage *src, int w, int h) {
    if (!src || w < 1 || h < 1) {
        return NULL;
    }
    PFImage *out = pf_image_new(w, h);
    if (!out) {
        return NULL;
    }
    for (int y = 0; y < h; y++) {
        int sy = (int)(((long long)y * src->h) / h);
        if (sy >= src->h) {
            sy = src->h - 1;
        }
        for (int x = 0; x < w; x++) {
            int sx = (int)(((long long)x * src->w) / w);
            if (sx >= src->w) {
                sx = src->w - 1;
            }
            out->px[(size_t)y * w + x] = src->px[(size_t)sy * src->w + sx];
        }
    }
    return out;
}

PFImage *pf_image_crop(const PFImage *src, int x, int y, int w, int h) {
    if (!src || x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > src->w ||
        y + h > src->h) {
        return NULL;
    }
    PFImage *out = pf_image_new(w, h);
    if (!out) {
        return NULL;
    }
    for (int row = 0; row < h; row++) {
        memcpy(out->px + (size_t)row * w,
               src->px + (size_t)(y + row) * src->w + x,
               sizeof(PFColor) * (size_t)w);
    }
    return out;
}

void pf_image_free(PFImage *img) {
    if (!img) {
        return;
    }
    free(img->px);
    free(img);
}

void pf_image_clear(PFImage *img) {
    if (!img || !img->px) {
        return;
    }
    memset(img->px, 0, sizeof(PFColor) * (size_t)img->w * (size_t)img->h);
}

void pf_image_fill(PFImage *img, PFColor c) {
    if (!img || !img->px) {
        return;
    }
    size_t n = (size_t)img->w * (size_t)img->h;
    for (size_t i = 0; i < n; i++) {
        img->px[i] = c;
    }
}

PFColor pf_image_get(const PFImage *img, int x, int y) {
    if (!img || !img->px || x < 0 || y < 0 || x >= img->w || y >= img->h) {
        return pf_color_rgba(0, 0, 0, 0);
    }
    return img->px[(size_t)y * (size_t)img->w + (size_t)x];
}

void pf_image_set(PFImage *img, int x, int y, PFColor c) {
    if (!img || !img->px || x < 0 || y < 0 || x >= img->w || y >= img->h) {
        return;
    }
    img->px[(size_t)y * (size_t)img->w + (size_t)x] = c;
}

PFColor pf_color_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    PFColor c = {r, g, b, a};
    return c;
}

bool pf_color_eq(PFColor a, PFColor b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

bool pf_color_is_transparent(PFColor c) {
    return c.a == 0;
}

static int hex_val(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

PFColor pf_color_from_hex(const char *hex, bool *ok) {
    bool good = false;
    PFColor c = pf_color_rgba(0, 0, 0, 255);
    if (hex) {
        while (*hex == ' ' || *hex == '\t') {
            hex++;
        }
        if (*hex == '#') {
            hex++;
        }
        size_t len = strlen(hex);
        while (len > 0 && (hex[len - 1] == ' ' || hex[len - 1] == '\n' ||
                           hex[len - 1] == '\r' || hex[len - 1] == '\t')) {
            len--;
        }
        if (len == 3) {
            int r = hex_val(hex[0]);
            int g = hex_val(hex[1]);
            int b = hex_val(hex[2]);
            if (r >= 0 && g >= 0 && b >= 0) {
                c = pf_color_rgba((uint8_t)(r * 17), (uint8_t)(g * 17),
                                  (uint8_t)(b * 17), 255);
                good = true;
            }
        } else if (len == 6 || len == 8) {
            int v[8];
            bool all = true;
            for (size_t i = 0; i < len; i++) {
                v[i] = hex_val(hex[i]);
                if (v[i] < 0) {
                    all = false;
                }
            }
            if (all) {
                c = pf_color_rgba((uint8_t)(v[0] * 16 + v[1]),
                                  (uint8_t)(v[2] * 16 + v[3]),
                                  (uint8_t)(v[4] * 16 + v[5]),
                                  len == 8 ? (uint8_t)(v[6] * 16 + v[7]) : 255);
                good = true;
            }
        }
    }
    if (ok) {
        *ok = good;
    }
    return c;
}

void pf_color_to_hex(PFColor c, char out[8]) {
    snprintf(out, 8, "#%02X%02X%02X", c.r, c.g, c.b);
}

void pf_color_to_hex_alpha(PFColor c, char out[10]) {
    snprintf(out, 10, "#%02X%02X%02X%02X", c.r, c.g, c.b, c.a);
}
