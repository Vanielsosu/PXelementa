#include "pf_noise.h"

#include <math.h>
#include <string.h>

typedef struct {
    uint32_t state;
} NoiseRng;

static uint32_t rng_next(NoiseRng *rng) {
    uint32_t x = rng->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x ? x : 0x9E3779B9u;
    return rng->state;
}

static double fade(double t) {
    return t * t * (3.0 - 2.0 * t);
}

static double hash01(int x, int y, uint32_t seed) {
    uint32_t h = seed;
    h ^= (uint32_t)x * 0x9E3779B1u;
    h ^= (uint32_t)y * 0x85EBCA77u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return (double)(h & 0x00FFFFFFu) / 16777216.0;
}

static double value_noise(double x, double y, uint32_t seed) {
    int xi = (int)floor(x);
    int yi = (int)floor(y);
    double tx = fade(x - (double)xi);
    double ty = fade(y - (double)yi);
    double a = hash01(xi, yi, seed);
    double b = hash01(xi + 1, yi, seed);
    double c = hash01(xi, yi + 1, seed);
    double d = hash01(xi + 1, yi + 1, seed);
    double top = a + (b - a) * tx;
    double bottom = c + (d - c) * tx;
    return top + (bottom - top) * ty;
}

static int distance2(PFColor a, PFColor b) {
    int dr = (int)a.r - (int)b.r;
    int dg = (int)a.g - (int)b.g;
    int db = (int)a.b - (int)b.b;
    return dr * dr * 3 + dg * dg * 4 + db * db * 2;
}

int pf_noise_nearest_colors(const PFPaletteBook *book, PFColor target, int count,
                            PFColor *out, int out_cap) {
    if (!book || book->count <= 0 || !out || out_cap <= 0) {
        return 0;
    }
    if (count < 1) {
        count = 1;
    }
    if (count > book->count) {
        count = book->count;
    }
    if (count > out_cap) {
        count = out_cap;
    }
    int order[PF_PALETTE_MAX];
    for (int i = 0; i < book->count; i++) {
        order[i] = i;
    }
    for (int i = 0; i < book->count - 1; i++) {
        for (int j = i + 1; j < book->count; j++) {
            if (distance2(book->colors[order[j]], target) <
                distance2(book->colors[order[i]], target)) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        out[i] = book->colors[order[i]];
        out[i].a = 255;
    }
    return count;
}

int pf_noise_generate(PFImage *image, int x0, int y0, int x1, int y1,
                      const PFColor *colors, int color_count, int density,
                      bool smooth, int cell, uint32_t seed) {
    if (!image || !colors || color_count <= 0) {
        return 0;
    }
    if (x0 > x1) {
        int t = x0;
        x0 = x1;
        x1 = t;
    }
    if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
    }
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= image->w) x1 = image->w - 1;
    if (y1 >= image->h) y1 = image->h - 1;
    if (x0 > x1 || y0 > y1) {
        return 0;
    }
    if (density < 1) density = 1;
    if (density > 100) density = 100;
    if (cell < 1) cell = 1;
    if (cell > 64) cell = 64;

    NoiseRng rng = {seed ? seed : 0x1234567u};
    double threshold = 1.0 - (double)density / 100.0;
    int painted = 0;
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            bool use = false;
            int index = 0;
            if (smooth) {
                double cover = value_noise((double)x / (double)cell,
                                           (double)y / (double)cell, seed);
                if (cover > threshold) {
                    use = true;
                    double v = value_noise((double)x / (double)(cell * 2) + 31.7,
                                           (double)y / (double)(cell * 2) + 11.3,
                                           seed ^ 0x9E3779B9u);
                    index = (int)(v * (double)color_count);
                    if (index >= color_count) index = color_count - 1;
                    if (index < 0) index = 0;
                }
            } else {
                if ((int)(rng_next(&rng) % 100u) < density) {
                    use = true;
                    index = (int)(rng_next(&rng) % (uint32_t)color_count);
                }
            }
            if (!use) {
                continue;
            }
            PFColor color = colors[index];
            color.a = 255;
            pf_image_set(image, x, y, color);
            painted++;
        }
    }
    return painted;
}
