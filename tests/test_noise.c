#include "pf_noise.h"
#include "pf_palette.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(bool cond, const char *message) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static bool allowed_color(PFColor c) {
    return (c.r == 255 && c.g == 0 && c.b == 0) ||
           (c.g == 255 && c.r == 0 && c.b == 0) ||
           (c.b == 255 && c.r == 0 && c.g == 0);
}

int main(void) {
    PFPaletteBook book;
    memset(&book, 0, sizeof(book));
    book.name = "Test";
    book.description = "test";
    book.count = 3;
    book.colors[0] = pf_color_rgba(255, 0, 0, 255);
    book.colors[1] = pf_color_rgba(0, 255, 0, 255);
    book.colors[2] = pf_color_rgba(0, 0, 255, 255);

    PFColor nearest[3];
    int count = pf_noise_nearest_colors(&book, book.colors[0], 2, nearest, 3);
    check(count == 2, "nearest returns requested count");
    check(nearest[0].r == 255 && nearest[0].g == 0 && nearest[0].b == 0,
          "nearest first is exact target");

    PFImage *image = pf_image_new(64, 64);
    check(image != NULL, "image alloc");
    int colors = 3;
    PFColor palette[3] = {book.colors[0], book.colors[1], book.colors[2]};

    int painted = pf_noise_generate(image, 0, 0, 63, 63, palette, colors, 100,
                                    true, 4, 12345u);
    check(painted > 4000, "smooth density 100 covers canvas");

    PFImage *copy = pf_image_clone(image);
    pf_image_clear(image);
    int again = pf_noise_generate(image, 0, 0, 63, 63, palette, colors, 100,
                                  true, 4, 12345u);
    check(again == painted, "deterministic count with same seed");
    check(memcmp(image->px, copy->px, sizeof(PFColor) * 64 * 64) == 0,
          "deterministic pixels with same seed");
    pf_image_free(copy);

    pf_image_clear(image);
    pf_noise_generate(image, 0, 0, 63, 63, palette, colors, 100, true, 4, 999u);
    bool differs = false;
    for (int y = 0; y < 64 && !differs; y++) {
        for (int x = 0; x < 64; x++) {
            PFColor c = pf_image_get(image, x, y);
            if (!allowed_color(c)) {
                differs = true;
                break;
            }
        }
    }
    check(!differs, "only allowed colours used");

    pf_image_clear(image);
    int sparse = pf_noise_generate(image, 0, 0, 63, 63, palette, colors, 10,
                                   true, 8, 7u);
    check(sparse < 64 * 64, "density 10 does not cover canvas");

    pf_image_clear(image);
    int scatter = pf_noise_generate(image, 0, 0, 63, 63, palette, colors, 100,
                                    false, 4, 1u);
    check(scatter == 64 * 64, "scatter density 100 covers canvas");

    const PFNoiseAlgorithm algorithms[] = {PF_NOISE_VORONOI,
                                           PF_NOISE_TURBULENCE};
    for (size_t a = 0; a < sizeof(algorithms) / sizeof(algorithms[0]); a++) {
        pf_image_clear(image);
        int generated = pf_noise_generate_ex(image, 0, 0, 63, 63, palette,
                                             colors, 60, algorithms[a], 6,
                                             424242u);
        check(generated > 0, "algorithm generated pixels");
        bool bad = false;
        for (int y = 0; y < 64 && !bad; y++) {
            for (int x = 0; x < 64; x++) {
                PFColor c = pf_image_get(image, x, y);
                if (c.a != 0 && !allowed_color(c)) {
                    bad = true;
                    break;
                }
            }
        }
        check(!bad, "algorithm uses palette colours only");
    }

    pf_image_free(image);
    if (failures) {
        fprintf(stderr, "%d noise failure(s)\n", failures);
        return 1;
    }
    printf("OK: noise checks passed\n");
    return 0;
}
