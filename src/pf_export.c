/*
 * PXelementa - PNG / JPEG / WebP export.
 *
 * The editor works in straight (non-premultiplied) RGBA.  PNG and WebP keep
 * the alpha channel; JPEG has no alpha, so transparent pixels are composited
 * over white before encoding.
 */
#include "pf_export.h"

#include <glib.h>
#include <png.h>
#include <webp/encode.h>

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jpeglib.h>

static char g_last_error[512];

const char *pf_export_last_error(void) {
    return g_last_error[0] ? g_last_error : "unknown export error";
}

static void set_error(const char *text) {
    snprintf(g_last_error, sizeof(g_last_error), "%s",
             text && *text ? text : "unknown export error");
}

const char *pf_export_format_extension(PFExportFormat format) {
    switch (format) {
    case PF_EXPORT_PNG:
        return ".png";
    case PF_EXPORT_JPEG:
        return ".jpg";
    case PF_EXPORT_WEBP:
        return ".webp";
    }
    return ".png";
}

const char *pf_export_format_label(PFExportFormat format) {
    switch (format) {
    case PF_EXPORT_PNG:
        return "PNG";
    case PF_EXPORT_JPEG:
        return "JPEG";
    case PF_EXPORT_WEBP:
        return "WebP";
    }
    return "PNG";
}

const char *pf_export_format_filter(PFExportFormat format) {
    switch (format) {
    case PF_EXPORT_PNG:
        return "*.png";
    case PF_EXPORT_JPEG:
        return "*.jpg;*.jpeg";
    case PF_EXPORT_WEBP:
        return "*.webp";
    }
    return "*.png";
}

static const char *extension_of(const char *path) {
    const char *slash = strrchr(path, '/');
    const char *dot = strrchr(slash ? slash + 1 : path, '.');
    return dot ? dot : "";
}

bool pf_export_format_from_path(const char *path, PFExportFormat *format) {
    if (!path || !format)
        return false;
    const char *ext = extension_of(path);
    if (g_ascii_strcasecmp(ext, ".png") == 0) {
        *format = PF_EXPORT_PNG;
        return true;
    }
    if (g_ascii_strcasecmp(ext, ".jpg") == 0 ||
        g_ascii_strcasecmp(ext, ".jpeg") == 0) {
        *format = PF_EXPORT_JPEG;
        return true;
    }
    if (g_ascii_strcasecmp(ext, ".webp") == 0) {
        *format = PF_EXPORT_WEBP;
        return true;
    }
    return false;
}

/* PNG ------------------------------------------------------------------- */

static bool save_png(const PFImage *img, const char *path, int quality) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        set_error("could not open the PNG file for writing");
        return false;
    }

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL,
                                               NULL);
    if (!png) {
        fclose(fp);
        set_error("could not initialise the PNG encoder");
        return false;
    }
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_write_struct(&png, NULL);
        fclose(fp);
        set_error("could not initialise the PNG encoder");
        return false;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        fclose(fp);
        set_error("PNG encoding failed");
        return false;
    }

    int level = 9 - (quality * 9) / 100;
    if (level < 0)
        level = 0;
    if (level > 9)
        level = 9;

    png_init_io(png, fp);
    png_set_compression_level(png, level);
    png_set_IHDR(png, info, (png_uint_32)img->w, (png_uint_32)img->h, 8,
                 PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);
    png_bytep row = (png_bytep)img->px;
    for (int y = 0; y < img->h; y++) {
        png_write_row(png, row);
        row += (size_t)img->w * 4;
    }
    png_write_end(png, NULL);
    png_destroy_write_struct(&png, &info);
    if (fclose(fp) != 0) {
        set_error("could not finish writing the PNG file");
        return false;
    }
    return true;
}

/* JPEG ------------------------------------------------------------------ */

static bool save_jpeg(const PFImage *img, const char *path, int quality) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        set_error("could not open the JPEG file for writing");
        return false;
    }

    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, fp);
    cinfo.image_width = (JDIMENSION)img->w;
    cinfo.image_height = (JDIMENSION)img->h;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);

    JSAMPLE *row = malloc((size_t)img->w * 3);
    if (!row) {
        jpeg_destroy_compress(&cinfo);
        fclose(fp);
        set_error("out of memory while exporting JPEG");
        return false;
    }
    while (cinfo.next_scanline < cinfo.image_height) {
        const PFColor *src = img->px + (size_t)cinfo.next_scanline * img->w;
        for (int x = 0; x < img->w; x++) {
            unsigned alpha = src[x].a;
            unsigned inv = 255u - alpha;
            row[x * 3 + 0] = (JSAMPLE)((src[x].r * alpha + 255u * inv) / 255u);
            row[x * 3 + 1] = (JSAMPLE)((src[x].g * alpha + 255u * inv) / 255u);
            row[x * 3 + 2] = (JSAMPLE)((src[x].b * alpha + 255u * inv) / 255u);
        }
        JSAMPROW rows[1] = {row};
        jpeg_write_scanlines(&cinfo, rows, 1);
    }
    free(row);
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    if (fclose(fp) != 0) {
        set_error("could not finish writing the JPEG file");
        return false;
    }
    return true;
}

/* WebP ------------------------------------------------------------------ */

static bool save_webp(const PFImage *img, const char *path, int quality,
                      bool lossless) {
    uint8_t *output = NULL;
    size_t size;
    if (lossless) {
        size = WebPEncodeLosslessRGBA((const uint8_t *)img->px, img->w, img->h,
                                      img->w * 4, &output);
    } else {
        size = WebPEncodeRGBA((const uint8_t *)img->px, img->w, img->h,
                              img->w * 4, (float)quality, &output);
    }
    if (size == 0 || output == NULL) {
        set_error("WebP encoding failed");
        WebPFree(output);
        return false;
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        WebPFree(output);
        set_error("could not open the WebP file for writing");
        return false;
    }
    bool ok = fwrite(output, 1, size, fp) == size;
    WebPFree(output);
    if (!ok || fclose(fp) != 0) {
        set_error("could not finish writing the WebP file");
        return false;
    }
    return true;
}

/* Public ---------------------------------------------------------------- */

bool pf_export_image(const PFImage *img, const char *path,
                     const PFExportOptions *options) {
    g_last_error[0] = '\0';
    if (!img || !path || !*path) {
        set_error("nothing to export");
        return false;
    }
    PFExportOptions defaults = {PF_EXPORT_PNG, 90, false};
    if (!options)
        options = &defaults;

    int quality = options->quality;
    if (quality < 1)
        quality = 1;
    if (quality > 100)
        quality = 100;

    const PFImage *export_img = img;
    PFImage *scaled = NULL;
    if (img->w > PF_EXPORT_MAX_DIM || img->h > PF_EXPORT_MAX_DIM) {
        int w = img->w;
        int h = img->h;
        if (w >= h) {
            h = (int)(((long long)h * PF_EXPORT_MAX_DIM) / w);
            w = PF_EXPORT_MAX_DIM;
        } else {
            w = (int)(((long long)w * PF_EXPORT_MAX_DIM) / h);
            h = PF_EXPORT_MAX_DIM;
        }
        if (w < 1) w = 1;
        if (h < 1) h = 1;
        scaled = pf_image_scale(img, w, h);
        if (!scaled) {
            set_error("not enough memory to scale the export");
            return false;
        }
        export_img = scaled;
    }

    bool ok;
    switch (options->format) {
    case PF_EXPORT_JPEG:
        ok = save_jpeg(export_img, path, quality);
        break;
    case PF_EXPORT_WEBP:
        ok = save_webp(export_img, path, quality, options->lossless);
        break;
    case PF_EXPORT_PNG:
    default:
        ok = save_png(export_img, path, quality);
        break;
    }
    pf_image_free(scaled);
    return ok;
}
