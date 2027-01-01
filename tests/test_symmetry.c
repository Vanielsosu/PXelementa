/*
 * Unit tests for symmetry point mirroring and custom canvas dimension parsing.
 */
#include <stdio.h>

#include "pf_image.h"
#include "pf_symmetry.h"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        g_checks++;                                                            \
        if (!(cond)) {                                                         \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
            g_failures++;                                                      \
        }                                                                      \
    } while (0)

#define CHECK_EQ_INT(a, b)                                                     \
    do {                                                                       \
        long va = (long)(a);                                                   \
        long vb = (long)(b);                                                   \
        g_checks++;                                                            \
        if (va != vb) {                                                        \
            fprintf(stderr, "FAIL %s:%d: %s == %s (%ld != %ld)\n", __FILE__,  \
                    __LINE__, #a, #b, va, vb);                                 \
            g_failures++;                                                      \
        }                                                                      \
    } while (0)

static void test_symmetry_modes(void)
{
    int ox[4], oy[4];

    /* Off: returns only the input point. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_NONE, 16, 16, 3, 5, ox, oy), 1);
    CHECK_EQ_INT(ox[0], 3);
    CHECK_EQ_INT(oy[0], 5);

    /* Horizontal mirror on even width (16): x=3 -> x=12. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_HORIZONTAL, 16, 16, 3, 5, ox, oy), 2);
    CHECK_EQ_INT(ox[0], 3);
    CHECK_EQ_INT(oy[0], 5);
    CHECK_EQ_INT(ox[1], 12);
    CHECK_EQ_INT(oy[1], 5);

    /* Vertical mirror on non-square canvas (128x96): y=10 -> y=85. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_VERTICAL, 128, 96, 20, 10, ox, oy), 2);
    CHECK_EQ_INT(ox[0], 20);
    CHECK_EQ_INT(oy[0], 10);
    CHECK_EQ_INT(ox[1], 20);
    CHECK_EQ_INT(oy[1], 85);

    /* 4-way radial mirror on 128x96. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_RADIAL, 128, 96, 1, 2, ox, oy), 4);
    CHECK_EQ_INT(ox[0], 1);   CHECK_EQ_INT(oy[0], 2);
    CHECK_EQ_INT(ox[1], 126); CHECK_EQ_INT(oy[1], 2);
    CHECK_EQ_INT(ox[2], 1);   CHECK_EQ_INT(oy[2], 93);
    CHECK_EQ_INT(ox[3], 126); CHECK_EQ_INT(oy[3], 93);

    /* Odd-width center pixel deduplication. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_HORIZONTAL, 15, 15, 7, 2, ox, oy), 1);
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_RADIAL, 15, 15, 7, 7, ox, oy), 1);
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_RADIAL, 15, 15, 7, 2, ox, oy), 2);

    /* Out-of-bounds returns 0. */
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_RADIAL, 16, 16, -1, 0, ox, oy), 0);
    CHECK_EQ_INT(pf_symmetry_points(PF_SYM_RADIAL, 16, 16, 16, 0, ox, oy), 0);
}

static void test_canvas_spec(void)
{
    int w = 0, h = 0;

    CHECK(pf_parse_canvas_spec("32", &w, &h));
    CHECK_EQ_INT(w, 32);
    CHECK_EQ_INT(h, 32);

    CHECK(pf_parse_canvas_spec("128x96", &w, &h));
    CHECK_EQ_INT(w, 128);
    CHECK_EQ_INT(h, 96);

    CHECK(pf_parse_canvas_spec("256X128", &w, &h));
    CHECK_EQ_INT(w, 256);
    CHECK_EQ_INT(h, 128);

    CHECK(pf_parse_canvas_spec("4096x1", &w, &h));
    CHECK_EQ_INT(w, 4096);
    CHECK_EQ_INT(h, 1);

    CHECK(!pf_parse_canvas_spec("", &w, &h));
    CHECK(!pf_parse_canvas_spec("0", &w, &h));
    CHECK(!pf_parse_canvas_spec("128x0", &w, &h));
    CHECK(!pf_parse_canvas_spec("5000x32", &w, &h));
    CHECK(!pf_parse_canvas_spec("32x", &w, &h));
    CHECK(!pf_parse_canvas_spec("abc", &w, &h));
    CHECK(!pf_parse_canvas_spec("-16x16", &w, &h));
}

int main(void)
{
    test_symmetry_modes();
    test_canvas_spec();
    if (g_failures == 0) {
        printf("OK: %d symmetry & canvas-spec checks passed\n", g_checks);
        return 0;
    }
    fprintf(stderr, "FAILED: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
