#include "pf_export.h"
#include "pf_image.h"

#include <glib/gstdio.h>
#include <png.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(bool cond, const char *message) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static long file_size(const char *path) {
    GStatBuf st;
    if (g_stat(path, &st) != 0)
        return -1;
    return (long)st.st_size;
}

static bool starts_with(const char *path, const unsigned char *magic,
                        size_t length) {
    unsigned char buffer[16] = {0};
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return false;
    size_t got = fread(buffer, 1, sizeof(buffer), fp);
    fclose(fp);
    return got >= length && memcmp(buffer, magic, length) == 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <artifact-dir>\n", argv[0]);
        return 2;
    }
    const char *dir = argv[1];
    g_mkdir_with_parents(dir, 0700);

    PFImage *image = pf_image_new(32, 32);
    check(image != NULL, "image alloc");
    if (!image)
        return 1;
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            pf_image_set(image, x, y,
                         pf_color_rgba((uint8_t)(x * 8), (uint8_t)(y * 8),
                                       (uint8_t)(255 - x * 4),
                                       (uint8_t)((x + y) % 2 ? 255 : 128)));
        }
    }

    char png[512];
    snprintf(png, sizeof(png), "%s/export.png", dir);
    PFExportOptions options = {PF_EXPORT_PNG, 90, false};
    check(pf_export_image(image, png, &options), "PNG export succeeds");
    static const unsigned char png_magic[8] = {0x89, 'P', 'N', 'G', '\r', '\n',
                                               0x1a, '\n'};
    check(starts_with(png, png_magic, sizeof(png_magic)), "PNG magic bytes");
    check(file_size(png) > 50, "PNG file is non-trivial");

    char jpg_high[512], jpg_low[512];
    snprintf(jpg_high, sizeof(jpg_high), "%s/export-high.jpg", dir);
    snprintf(jpg_low, sizeof(jpg_low), "%s/export-low.jpg", dir);
    options.format = PF_EXPORT_JPEG;
    options.quality = 95;
    check(pf_export_image(image, jpg_high, &options), "JPEG high quality export");
    options.quality = 20;
    check(pf_export_image(image, jpg_low, &options), "JPEG low quality export");
    static const unsigned char jpeg_magic[2] = {0xff, 0xd8};
    check(starts_with(jpg_high, jpeg_magic, sizeof(jpeg_magic)), "JPEG magic bytes");
    check(file_size(jpg_high) > file_size(jpg_low),
          "higher JPEG quality produces larger file");

    char webp[512], webp_lossless[512];
    snprintf(webp, sizeof(webp), "%s/export.webp", dir);
    snprintf(webp_lossless, sizeof(webp_lossless), "%s/export-lossless.webp", dir);
    options.format = PF_EXPORT_WEBP;
    options.quality = 80;
    options.lossless = false;
    check(pf_export_image(image, webp, &options), "WebP export succeeds");
    options.lossless = true;
    check(pf_export_image(image, webp_lossless, &options),
          "WebP lossless export succeeds");
    static const unsigned char riff_magic[4] = {'R', 'I', 'F', 'F'};
    check(starts_with(webp, riff_magic, sizeof(riff_magic)), "WebP RIFF magic");
    check(file_size(webp) > 20, "WebP file is non-trivial");

    PFExportFormat detected = PF_EXPORT_PNG;
    check(pf_export_format_from_path("x.JPG", &detected) && detected == PF_EXPORT_JPEG,
          "format detection from extension");
    check(pf_export_format_from_path("x.webp", &detected) && detected == PF_EXPORT_WEBP,
          "WebP extension detection");

    PFImage *scaled = pf_image_scale(image, 64, 48);
    check(scaled != NULL && scaled->w == 64 && scaled->h == 48,
          "scale dimensions");
    if (scaled) {
        check(pf_color_eq(pf_image_get(scaled, 0, 0), pf_image_get(image, 0, 0)),
              "scaled origin pixel");
        check(pf_color_eq(pf_image_get(scaled, 63, 47),
                          pf_image_get(image, 31, 31)),
              "scaled corner pixel");
        pf_image_free(scaled);
    }

    PFImage *crop = pf_image_crop(image, 8, 8, 16, 12);
    check(crop != NULL && crop->w == 16 && crop->h == 12, "crop dimensions");
    if (crop) {
        check(pf_color_eq(pf_image_get(crop, 0, 0), pf_image_get(image, 8, 8)),
              "crop origin pixel");
        check(pf_color_eq(pf_image_get(crop, 15, 11),
                          pf_image_get(image, 23, 19)),
              "crop corner pixel");
        pf_image_free(crop);
    }

    PFImage wide_stack = {5000, 10, NULL};
    wide_stack.px = calloc(5000 * 10, sizeof(PFColor));
    PFImage *wide = wide_stack.px ? &wide_stack : NULL;
    check(wide != NULL, "wide image alloc");
    if (wide) {
        char capped[512];
        snprintf(capped, sizeof(capped), "%s/export-capped.png", dir);
        options.format = PF_EXPORT_PNG;
        options.quality = 50;
        check(pf_export_image(wide, capped, &options), "oversize export succeeds");
        png_image info;
        memset(&info, 0, sizeof(info));
        info.version = PNG_IMAGE_VERSION;
        if (png_image_begin_read_from_file(&info, capped)) {
            check(info.width == PF_EXPORT_MAX_DIM,
                  "export is capped to 4096 pixels wide");
            png_image_free(&info);
        } else {
            check(false, "capped PNG readable");
        }
        free(wide_stack.px);
    }

    pf_image_free(image);
    if (failures) {
        fprintf(stderr, "%d export failure(s)\n", failures);
        return 1;
    }
    printf("OK: export and crop checks passed\n");
    return 0;
}
