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

static double voronoi_field(double x, double y, int cell, uint32_t seed,
                            double *color_value) {
    double fx = x / (double)cell;
    double fy = y / (double)cell;
    int gx = (int)floor(fx);
    int gy = (int)floor(fy);
    double best = 1e9;
    double site_color = 0.0;
    for (int oy = -1; oy <= 1; oy++) {
        for (int ox = -1; ox <= 1; ox++) {
            int cx = gx + ox;
            int cy = gy + oy;
            double sx = (double)cx + hash01(cx, cy, seed);
            double sy = (double)cy + hash01(cx + 7919, cy + 104729,
                                            seed ^ 0xA5A5A5A5u);
            double dx = fx - sx;
            double dy = fy - sy;
            double d = sqrt(dx * dx + dy * dy);
            if (d < best) {
                best = d;
                site_color = hash01(cx + 31, cy + 17, seed ^ 0x5EED5EEDu);
            }
        }
    }
    if (color_value) {
        *color_value = site_color;
    }
    return 1.0 - best; /* bright inside cells, dark at cell borders */
}

static double turbulence_field(double x, double y, int cell, uint32_t seed) {
    double value = 0.0;
    double amplitude = 0.5;
    double frequency = 1.0 / (double)cell;
    for (int octave = 0; octave < 4; octave++) {
        value += amplitude * value_noise(x * frequency, y * frequency,
                                         seed + (uint32_t)octave * 1013u);
        frequency *= 2.0;
        amplitude *= 0.5;
    }
    return value / 0.9375; /* 0.5 + 0.25 + 0.125 + 0.0625 */
}

int pf_noise_generate_ex(PFImage *image, int x0, int y0, int x1, int y1,
                         const PFColor *colors, int color_count, int density,
                         PFNoiseAlgorithm algorithm, int cell, uint32_t seed) {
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
            double color_value = 0.0;
            switch (algorithm) {
            case PF_NOISE_SMOOTH: {
                double cover = value_noise((double)x / (double)cell,
                                           (double)y / (double)cell, seed);
                if (cover > threshold) {
                    use = true;
                    color_value = value_noise(
                        (double)x / (double)(cell * 2) + 31.7,
                        (double)y / (double)(cell * 2) + 11.3,
                        seed ^ 0x9E3779B9u);
                }
                break;
            }
            case PF_NOISE_VORONOI: {
                double cover = voronoi_field((double)x, (double)y, cell, seed,
                                             &color_value);
                if (cover > threshold) {
                    use = true;
                }
                break;
            }
            case PF_NOISE_TURBULENCE: {
                double cover = turbulence_field((double)x, (double)y, cell, seed);
                if (cover > threshold) {
                    use = true;
                    color_value = value_noise(
                        (double)x / (double)(cell * 2) + 5.1,
                        (double)y / (double)(cell * 2) + 9.7,
                        seed ^ 0xC001CAFEu);
                }
                break;
            }
            case PF_NOISE_UNIFORM:
            default:
                if ((int)(rng_next(&rng) % 100u) < density) {
                    use = true;
                }
                break;
            }
            if (!use) {
                continue;
            }
            if (algorithm == PF_NOISE_UNIFORM) {
                index = (int)(rng_next(&rng) % (uint32_t)color_count);
            } else {
                index = (int)(color_value * (double)color_count);
                if (index >= color_count) index = color_count - 1;
                if (index < 0) index = 0;
            }
            PFColor color = colors[index];
            color.a = 255;
            pf_image_set(image, x, y, color);
            painted++;
        }
    }
    return painted;
}

int pf_noise_generate(PFImage *image, int x0, int y0, int x1, int y1,
                      const PFColor *colors, int color_count, int density,
                      bool smooth, int cell, uint32_t seed) {
    return pf_noise_generate_ex(image, x0, y0, x1, y1, colors, color_count,
                                density,
                                smooth ? PF_NOISE_SMOOTH : PF_NOISE_UNIFORM,
                                cell, seed);
}
