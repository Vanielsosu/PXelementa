
#include "pf_image.h"
#include "pf_noise.h"
#include "pf_palette.h"
#include "pf_png.h"
#include "pf_tga.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint32_t rng_state = 0xC0FFEEu;

static uint32_t rnd(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static int rnd_range(int lo, int hi) {
    return lo + (int)(rnd() % (uint32_t)(hi - lo + 1));
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char path[1024];
    snprintf(path, sizeof(path), "%s/perf-random.tga", dir);

    const PFPaletteBook *book = pf_palette_book_at(0);
    int failures = 0;
    long long pixels = 0;
    long long writes = 0;

    double start = now_ms();
    for (int round = 0; round < 24; round++) {
        int w = rnd_range(8, 512);
        int h = rnd_range(8, 512);
        PFImage *image = pf_image_new(w, h);
        if (!image) {
            failures++;
            continue;
        }
        PFColor fill = pf_color_rgba((uint8_t)rnd(), (uint8_t)rnd(),
                                     (uint8_t)rnd(), 255);
        pf_image_fill(image, fill);
        int writes_this = rnd_range(200, 4000);
        for (int i = 0; i < writes_this; i++) {
            int x = rnd_range(0, w - 1);
            int y = rnd_range(0, h - 1);
            PFColor color = pf_color_rgba((uint8_t)rnd(), (uint8_t)rnd(),
                                          (uint8_t)rnd(), (uint8_t)rnd());
            pf_image_set(image, x, y, color);
            PFColor read = pf_image_get(image, x, y);
            if (read.r != color.r || read.g != color.g || read.b != color.b ||
                read.a != color.a) {
                failures++;
            }
        }
        writes += writes_this;
        pixels += (long long)w * h;

        if (pf_tga_save(path, image) != PF_TGA_OK) {
            failures++;
        }
        PFImage *loaded = NULL;
        if (pf_tga_load(path, &loaded) != PF_TGA_OK || !loaded) {
            failures++;
        } else {
            if (loaded->w != image->w || loaded->h != image->h) {
                failures++;
            }
            pf_image_free(loaded);
        }

        if (round < 4) {
            char png_path[1024];
            snprintf(png_path, sizeof(png_path), "%s/perf-random-%d.png", dir, round);
            if (pf_png_save(png_path, image) != PF_PNG_OK) {
                failures++;
            }
        }

        if (book) {
            PFColor nearest[32];
            int ncolors = pf_noise_nearest_colors(book, fill, rnd_range(1, 30),
                                                  nearest, 32);
            if (ncolors < 1) {
                failures++;
            }
            int area = w * h;
            int density = rnd_range(1, 100);
            int cell = rnd_range(1, 16);
            PFNoiseAlgorithm algorithm = (PFNoiseAlgorithm)(round % 4);
            pf_image_fill(image, pf_color_rgba(0, 0, 0, 0));
            int painted = pf_noise_generate_ex(image, 0, 0, w - 1, h - 1,
                                               nearest, ncolors, density,
                                               algorithm, cell, rnd());
            if (painted < 0 || painted > area) {
                failures++;
            }
        }
        pf_image_free(image);
    }
    double elapsed = now_ms() - start;

    double palette_start = now_ms();
    for (int i = 0; i < 20000; i++) {
        PFColor target = pf_color_rgba((uint8_t)rnd(), (uint8_t)rnd(),
                                       (uint8_t)rnd(), 255);
        PFColor out[32];
        pf_noise_nearest_colors(book, target, 8, out, 32);
    }
    double palette_ms = now_ms() - palette_start;

    printf("perf_core: %.1f ms total, %lld random pixels, %lld random writes\n",
           elapsed, pixels, writes);
    printf("perf_core: %d rounds, tga roundtrip each, 5 png exports, noise each\n",
           24);
    printf("perf_core: 20000 nearest-palette searches in %.1f ms\n", palette_ms);
    if (failures) {
        fprintf(stderr, "FAIL: %d integrity errors\n", failures);
        return 1;
    }
    printf("OK: performance/integrity run passed\n");
    return 0;
}
