#include "pf_png.h"

#include <png.h>
#include <stdio.h>
#include <string.h>

static char g_last_error[256];

const char *pf_png_last_error(void) {
    return g_last_error[0] ? g_last_error : "unknown PNG error";
}

PF_PngStatus pf_png_save(const char *path, const PFImage *img) {
    g_last_error[0] = '\0';
    if (!path || !img) {
        snprintf(g_last_error, sizeof(g_last_error), "invalid arguments");
        return PF_PNG_ERR_ENCODE;
    }

    png_image image;
    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;
    image.width = (png_uint_32)img->w;
    image.height = (png_uint_32)img->h;
    image.format = PNG_FORMAT_RGBA;

    if (!png_image_write_to_file(&image, path, 0, img->px, 0, NULL)) {
        snprintf(g_last_error, sizeof(g_last_error), "%s",
                 image.message[0] ? image.message : "PNG encoder failed");
        if (!image.message[0]) {
            return PF_PNG_ERR_OPEN;
        }
        return PF_PNG_ERR_ENCODE;
    }
    return PF_PNG_OK;
}
