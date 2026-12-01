#define _DEFAULT_SOURCE

/*
 * PXelementa core tests: images, palettes, TGA round-trips, PNG export
 * and the shared JSON configuration.
 *
 * Build/run via `make test` or scripts/test.sh.
 */
#include <png.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "pf_config.h"
#include "pf_hotkeys.h"
#include "pf_i18n.h"
#include "pf_image.h"
#include "pf_palette.h"
#include "pf_png.h"
#include "pf_tga.h"

static int g_failures = 0;
static int g_checks = 0;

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

static void *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    if (n < 0) {
        fclose(f);
        return NULL;
    }
    void *buf = malloc((size_t)n);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

static void test_image(void) {
    PFImage *img = pf_image_new(16, 16);
    CHECK(img != NULL);
    CHECK(!pf_image_size_ok(0, 16));
    CHECK(!pf_image_size_ok(16, 0));
    CHECK(!pf_image_size_ok(PF_MAX_CANVAS + 1, 4));
    CHECK(pf_image_new(17, 0) == NULL);

    pf_image_fill(img, pf_color_rgba(1, 2, 3, 255));
    PFColor c = pf_image_get(img, 15, 15);
    CHECK_EQ_INT(c.r, 1);
    CHECK_EQ_INT(c.a, 255);
    pf_image_set(img, 3, 4, pf_color_rgba(9, 8, 7, 6));
    c = pf_image_get(img, 3, 4);
    CHECK_EQ_INT(c.g, 8);
    CHECK_EQ_INT(c.a, 6);

    PFImage *copy = pf_image_clone(img);
    CHECK(copy != NULL);
    CHECK_EQ_INT(copy->w, img->w);
    pf_image_set(copy, 0, 0, pf_color_rgba(0, 0, 0, 0));
    CHECK(!pf_color_eq(pf_image_get(copy, 0, 0), pf_image_get(img, 0, 0)));
    pf_image_free(copy);
    pf_image_free(img);

    CHECK(pf_image_get(NULL, 1, 1).a == 0);

    bool ok = false;
    PFColor col = pf_color_from_hex("#FF8000", &ok);
    CHECK(ok);
    CHECK_EQ_INT(col.r, 0xFF);
    CHECK_EQ_INT(col.g, 0x80);
    CHECK_EQ_INT(col.b, 0x00);
    CHECK_EQ_INT(col.a, 255);

    col = pf_color_from_hex("#f80", &ok);
    CHECK(ok);
    CHECK_EQ_INT(col.r, 0xFF);
    CHECK_EQ_INT(col.g, 0x88);
    CHECK_EQ_INT(col.b, 0x00);

    col = pf_color_from_hex("#11223344", &ok);
    CHECK(ok);
    CHECK_EQ_INT(col.a, 0x44);

    pf_color_from_hex("nope", &ok);
    CHECK(!ok);
    pf_color_from_hex("#12345", &ok);
    CHECK(!ok);

    char hex[8];
    pf_color_to_hex(pf_color_rgba(0xAB, 0xCD, 0xEF, 255), hex);
    CHECK(strcmp(hex, "#ABCDEF") == 0);
}

static void test_palette(void) {
    int builtin = pf_palette_book_count();
    CHECK_EQ_INT(builtin, PF_PALETTE_BUILTIN_COUNT);
    CHECK(builtin >= 15);
    for (int i = 0; i < builtin; i++) {
        const PFPaletteBook *book = pf_palette_book_at(i);
        CHECK(book != NULL);
        CHECK(book->count > 0);
        CHECK(book->count <= 30); /* the "20-30 shades" constraint */
        CHECK(book->name != NULL && book->name[0] != '\0');
        for (int k = 0; k < book->count; k++) {
            CHECK(book->colors[k].a != 0);
        }
    }
    const PFPaletteBook *pico = pf_palette_book_find("PICO-8");
    CHECK(pico != NULL);
    CHECK_EQ_INT(pico->count, 16);
    CHECK(pf_palette_book_find("Missing") == NULL);
    CHECK(pf_palette_book_at(-1) == NULL);
    CHECK(pf_palette_book_at(999) == NULL);
    CHECK(pf_palette_book_name_valid("Sweetie 16"));
    CHECK(!pf_palette_book_name_valid("nope"));

    pf_palette_set_custom("Test Book=#FF0000,#00FF00,#0000FF;"
                          "Night=#000000,#FFFFFF");
    CHECK_EQ_INT(pf_palette_book_count(), builtin + 2);
    const PFPaletteBook *custom = pf_palette_book_find("Test Book");
    CHECK(custom != NULL);
    CHECK_EQ_INT(custom->count, 3);
    CHECK(custom->colors[0].r == 255 && custom->colors[1].g == 255);
    CHECK(pf_palette_book_find("Night") != NULL);
    /* Invalid encodings are rejected without crashing. */
    pf_palette_set_custom("BadName=#12345,#FFFFFF");
    CHECK_EQ_INT(pf_palette_book_count(), builtin);
    pf_palette_set_custom("PICO-8=#FF0000,#00FF00");
    CHECK_EQ_INT(pf_palette_book_count(), builtin);
    pf_palette_set_custom("Too=#FF0000;Dup=#FFFFFF,#000000;Dup=#111111,#222222");
    CHECK_EQ_INT(pf_palette_book_count(), builtin + 1);
    pf_palette_set_custom("");
    CHECK_EQ_INT(pf_palette_book_count(), builtin);
    (void)custom;
}

static void test_tga_roundtrip(void) {
    PFImage *img = pf_image_new(64, 64);
    for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 64; x++) {
            PFColor c = pf_color_rgba((uint8_t)(x * 4), (uint8_t)(y * 4),
                                      (uint8_t)((x + y) * 2),
                                      (uint8_t)((x * 3 + y * 5) & 0xFF));
            pf_image_set(img, x, y, c);
        }
    }
    CHECK_EQ_INT(pf_tga_save("test-artifacts/roundtrip.tga", img), PF_TGA_OK);

    PFImage *loaded = NULL;
    CHECK_EQ_INT(pf_tga_load("test-artifacts/roundtrip.tga", &loaded), PF_TGA_OK);
    CHECK(loaded != NULL);
    if (loaded) {
        CHECK_EQ_INT(loaded->w, 64);
        CHECK_EQ_INT(loaded->h, 64);
        for (int y = 0; y < 64 && g_failures == 0; y++) {
            for (int x = 0; x < 64; x++) {
                PFColor a = pf_image_get(img, x, y);
                PFColor b = pf_image_get(loaded, x, y);
                if (!pf_color_eq(a, b)) {
                    fprintf(stderr, "FAIL tga pixel %d,%d mismatch\n", x, y);
                    g_failures++;
                    break;
                }
            }
        }
        pf_image_free(loaded);
    }
    pf_image_free(img);

    PFImage *bad = NULL;
    CHECK_EQ_INT(pf_tga_load("test-artifacts/does-not-exist.tga", &bad), PF_TGA_ERR_OPEN);
    CHECK(bad == NULL);
}

/* Hand-built 24-bit, bottom-left origin TGA. */
static void test_tga_24bit_bottom_origin(void) {
    const int w = 2, h = 2;
    unsigned char data[18 + w * h * 3];
    memset(data, 0, sizeof(data));
    data[2] = 2; /* uncompressed true-colour */
    data[12] = (unsigned char)w;
    data[14] = (unsigned char)h;
    data[16] = 24;
    data[17] = 0x00; /* bottom-left origin */
    /* file row 0 is the BOTTOM row: blue, green; row 1 top: red, white */
    const unsigned char px[4][3] = {
        {255, 0, 0},   /* bottom-left: blue */
        {0, 255, 0},   /* bottom-right: green */
        {0, 0, 255},   /* top-left: red */
        {255, 255, 255} /* top-right: white */
    };
    memcpy(data + 18, px, sizeof(px));
    FILE *f = fopen("test-artifacts/24bit.tga", "wb");
    CHECK(f != NULL);
    if (f) {
        fwrite(data, 1, sizeof(data), f);
        fclose(f);
    }
    PFImage *img = NULL;
    CHECK_EQ_INT(pf_tga_load("test-artifacts/24bit.tga", &img), PF_TGA_OK);
    if (img) {
        PFColor top_left = pf_image_get(img, 0, 0);
        PFColor top_right = pf_image_get(img, 1, 0);
        PFColor bottom_left = pf_image_get(img, 0, 1);
        CHECK_EQ_INT(top_left.r, 255);
        CHECK_EQ_INT(top_left.a, 255);
        CHECK_EQ_INT(top_right.r, 255);
        CHECK_EQ_INT(top_right.g, 255);
        CHECK_EQ_INT(bottom_left.b, 255);
        pf_image_free(img);
    }
}

/* Hand-built RLE 32-bit top-left-origin TGA: one run of 4 red pixels,
 * then one raw packet of 4 different pixels. */
static void test_tga_rle(void) {
    const int w = 4, h = 2;
    unsigned char data[18 + 1 + 4 + 1 + 4 * 4];
    size_t n = 0;
    memset(data, 0, sizeof(data));
    data[2] = 10; /* RLE true-colour */
    data[12] = (unsigned char)w;
    data[14] = (unsigned char)h;
    data[16] = 32;
    data[17] = 0x28;
    n = 18;
    data[n++] = 0x83; /* RLE packet, count 4 */
    unsigned char red[4] = {0, 0, 255, 255}; /* BGRA */
    memcpy(data + n, red, 4);
    n += 4;
    data[n++] = 0x03; /* raw packet, count 4 */
    const unsigned char raw[4][4] = {
        {10, 20, 30, 40}, {40, 30, 20, 10}, {1, 2, 3, 4}, {4, 3, 2, 1}};
    memcpy(data + n, raw, sizeof(raw));
    n += sizeof(raw);

    FILE *f = fopen("test-artifacts/rle.tga", "wb");
    CHECK(f != NULL);
    if (f) {
        fwrite(data, 1, n, f);
        fclose(f);
    }
    PFImage *img = NULL;
    CHECK_EQ_INT(pf_tga_load("test-artifacts/rle.tga", &img), PF_TGA_OK);
    if (img) {
        CHECK_EQ_INT(img->w, 4);
        CHECK_EQ_INT(img->h, 2);
        for (int x = 0; x < 4; x++) {
            PFColor top = pf_image_get(img, x, 0);
            CHECK_EQ_INT(top.r, 255);
            CHECK_EQ_INT(top.a, 255);
        }
        PFColor p = pf_image_get(img, 0, 1);
        CHECK_EQ_INT(p.b, 10); /* file BGR -> RGB */
        CHECK_EQ_INT(p.g, 20);
        CHECK_EQ_INT(p.r, 30);
        CHECK_EQ_INT(p.a, 40);
        pf_image_free(img);
    }
}

static void test_png(void) {
    PFImage *img = pf_image_new(16, 16);
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            pf_image_set(img, x, y,
                         pf_color_rgba((uint8_t)(x * 16), (uint8_t)(y * 16),
                                       (uint8_t)((x ^ y) * 16), 255));
        }
    }
    CHECK_EQ_INT(pf_png_save("test-artifacts/export.png", img), PF_PNG_OK);

    size_t size = 0;
    unsigned char *data = (unsigned char *)read_file("test-artifacts/export.png", &size);
    CHECK(data != NULL);
    if (data) {
        static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
        CHECK(size > 8 && memcmp(data, sig, 8) == 0);
        CHECK(size > 24);
        if (size > 24) {
            unsigned int pw = (unsigned int)data[16] << 24 | (unsigned int)data[17] << 16 |
                              (unsigned int)data[18] << 8 | data[19];
            unsigned int ph = (unsigned int)data[20] << 24 | (unsigned int)data[21] << 16 |
                              (unsigned int)data[22] << 8 | data[23];
            CHECK_EQ_INT(pw, 16);
            CHECK_EQ_INT(ph, 16);
        }
        free(data);
    }

    /* Decode with libpng's simplified API and compare every pixel. */
    png_image decoded;
    memset(&decoded, 0, sizeof(decoded));
    decoded.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_file(&decoded, "test-artifacts/export.png")) {
        decoded.format = PNG_FORMAT_RGBA;
        size_t buf_size = PNG_IMAGE_SIZE(decoded);
        unsigned char *buf = (unsigned char *)malloc(buf_size);
        CHECK(buf != NULL);
        if (buf) {
            CHECK(png_image_finish_read(&decoded, NULL, buf, 0, NULL));
            bool same = true;
            for (int y = 0; y < 16 && same; y++) {
                for (int x = 0; x < 16; x++) {
                    const unsigned char *p = buf + ((size_t)y * 16 + (size_t)x) * 4;
                    PFColor c = pf_image_get(img, x, y);
                    if (p[0] != c.r || p[1] != c.g || p[2] != c.b || p[3] != c.a) {
                        same = false;
                        break;
                    }
                }
            }
            CHECK(same);
            free(buf);
        }
        png_image_free(&decoded);
    } else {
        CHECK(false);
    }
    pf_image_free(img);
}

static void test_config(void) {
    PFConfig cfg;
    pf_config_defaults(&cfg);
    CHECK_EQ_INT(cfg.default_grid, 32);
    CHECK_EQ_INT(cfg.default_brush, 1);
    CHECK_EQ_INT(cfg.zoom, 8);
    CHECK(cfg.show_grid);
    CHECK(strcmp(cfg.palette_book, "PICO-8") == 0);
    CHECK(strcmp(cfg.language, "en") == 0);
    CHECK(cfg.custom_palettes[0] == '\0');
    CHECK(strstr(cfg.hotkeys, "noise=Ctrl+Shift+N") != NULL);
    CHECK(strstr(cfg.hotkeys, "select-none=Ctrl+Shift+A") != NULL);
    CHECK(pf_language_valid("ja"));
    CHECK(!pf_language_valid("xx"));
    CHECK(strcmp(pf_tr("New"), "New") == 0);

    cfg.default_grid = 64;
    cfg.default_brush = 3;
    cfg.zoom = 12;
    cfg.show_grid = false;
    snprintf(cfg.palette_book, sizeof(cfg.palette_book), "DawnBringer 24");
    snprintf(cfg.language, sizeof(cfg.language), "ru");
    snprintf(cfg.custom_palettes, sizeof(cfg.custom_palettes),
             "Mine=#FF0000,#00FF00,#0000FF");
    snprintf(cfg.hotkeys, sizeof(cfg.hotkeys),
             "new=Ctrl+N;noise=Ctrl+Shift+M;settings=Ctrl+comma");
    snprintf(cfg.checker_light, sizeof(cfg.checker_light), "#123456");
    cfg.window_width = 1000;
    cfg.window_height = 700;
    CHECK(pf_config_save(&cfg));

    PFConfig loaded;
    CHECK(pf_config_load(&loaded));
    CHECK_EQ_INT(loaded.default_grid, 64);
    CHECK_EQ_INT(loaded.default_brush, 3);
    CHECK_EQ_INT(loaded.zoom, 12);
    CHECK(!loaded.show_grid);
    CHECK(strcmp(loaded.palette_book, "DawnBringer 24") == 0);
    CHECK(strcmp(loaded.language, "ru") == 0);
    CHECK(strcmp(loaded.custom_palettes, "Mine=#FF0000,#00FF00,#0000FF") == 0);
    CHECK(strcmp(loaded.hotkeys, "new=Ctrl+N;noise=Ctrl+Shift+M;settings=Ctrl+comma") == 0);
    char accel[64] = {0};
    CHECK(pf_hotkey_to_gtk("Ctrl+Shift+M", accel, sizeof(accel)));
    CHECK(strcmp(accel, "<Primary><Shift>m") == 0);
    CHECK(pf_palette_book_find("Mine") != NULL);
    CHECK(!pf_palette_book_find("PICO-8") == false);

    setenv("PXELEMENTA_OUTPUT_DIR", "test-artifacts/out", 1);
    CHECK(strcmp(pf_output_dir(), "test-artifacts/out") == 0);
    CHECK(pf_output_dir_ensure());
    unsetenv("PXELEMENTA_OUTPUT_DIR");
    CHECK(strcmp(loaded.checker_light, "#123456") == 0);
    CHECK_EQ_INT(loaded.window_width, 1000);
    CHECK_EQ_INT(loaded.window_height, 700);

    /* Unknown keys must be tolerated, invalid values clamped. */
    FILE *f = fopen(pf_config_path(), "wb");
    CHECK(f != NULL);
    if (f) {
        fputs("{\n"
              "  \"default_grid\": 33,\n"
              "  \"zoom\": 999,\n"
              "  \"palette_book\": \"No Such Book\",\n"
              "  \"checker_light\": \"oops\",\n"
              "  \"future_key\": true\n"
              "}\n",
              f);
        fclose(f);
    }
    CHECK(pf_config_load(&loaded));
    CHECK_EQ_INT(loaded.default_grid, 32);
    CHECK_EQ_INT(loaded.zoom, 32);
    CHECK(strcmp(loaded.palette_book, "PICO-8") == 0);
    CHECK(strcmp(loaded.language, "en") == 0);
    CHECK(strcmp(loaded.checker_light, "#3A3A40") == 0);
}

int main(void) {
    mkdir("test-artifacts", 0755);
    /* Point the configuration code at a throw-away file before first use. */
    setenv("PXELEMENTA_CONFIG", "test-artifacts/settings.json", 1);

    test_image();
    test_palette();
    test_tga_roundtrip();
    test_tga_24bit_bottom_origin();
    test_tga_rle();
    test_png();
    test_config();

    if (g_failures == 0) {
        printf("OK: %d checks passed\n", g_checks);
        return 0;
    }
    fprintf(stderr, "FAILED: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
