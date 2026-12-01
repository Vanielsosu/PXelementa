#include "pf_tga.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *pf_tga_status_string(PFTgaStatus status) {
    switch (status) {
    case PF_TGA_OK:
        return "OK";
    case PF_TGA_ERR_OPEN:
        return "could not open the file";
    case PF_TGA_ERR_READ:
        return "the file ended unexpectedly";
    case PF_TGA_ERR_FORMAT:
        return "not a valid TGA image";
    case PF_TGA_ERR_UNSUPPORTED:
        return "unsupported TGA variant (only 24/32-bit true colour)";
    case PF_TGA_ERR_MEMORY:
        return "out of memory";
    case PF_TGA_ERR_WRITE:
        return "could not write the file";
    }
    return "unknown TGA error";
}

static int read_exact(FILE *f, void *buf, size_t len) {
    return fread(buf, 1, len, f) == len;
}

/* Reads one BGR(A) pixel from the stream. */
static int read_pixel(FILE *f, int bpp, PFColor *out) {
    unsigned char raw[4] = {0, 0, 0, 0};
    size_t n = (size_t)(bpp / 8);
    if (n < 3 || n > 4) {
        return 0;
    }
    if (!read_exact(f, raw, n)) {
        return 0;
    }
    out->r = raw[2];
    out->g = raw[1];
    out->b = raw[0];
    out->a = (n == 4) ? raw[3] : 255;
    return 1;
}

PFTgaStatus pf_tga_load(const char *path, PFImage **out) {
    if (!path || !out) {
        return PF_TGA_ERR_FORMAT;
    }
    *out = NULL;
    FILE *f = fopen(path, "rb");
    if (!f) {
        return PF_TGA_ERR_OPEN;
    }

    unsigned char hdr[18];
    if (!read_exact(f, hdr, sizeof(hdr))) {
        fclose(f);
        return PF_TGA_ERR_READ;
    }

    int id_len = hdr[0];
    int cmap_type = hdr[1];
    int image_type = hdr[2];
    int cmap_first = hdr[3] | (hdr[4] << 8);
    int cmap_len = hdr[5] | (hdr[6] << 8);
    int cmap_entry = hdr[7];
    int width = hdr[12] | (hdr[13] << 8);
    int height = hdr[14] | (hdr[15] << 8);
    int bpp = hdr[16];
    int descriptor = hdr[17];

    (void)cmap_first;

    if (image_type != 2 && image_type != 10) {
        fclose(f);
        return PF_TGA_ERR_UNSUPPORTED;
    }
    if (image_type == 2 && cmap_type != 0) {
        fclose(f);
        return PF_TGA_ERR_UNSUPPORTED;
    }
    if (!pf_image_size_ok(width, height)) {
        fclose(f);
        return PF_TGA_ERR_FORMAT;
    }
    if (bpp != 24 && bpp != 32) {
        fclose(f);
        return PF_TGA_ERR_UNSUPPORTED;
    }
    if (id_len > 0 && fseek(f, id_len, SEEK_CUR) != 0) {
        fclose(f);
        return PF_TGA_ERR_READ;
    }
    if (cmap_type != 0) {
        long skip = (long)cmap_len * (long)((cmap_entry + 7) / 8);
        if (skip > 0 && fseek(f, skip, SEEK_CUR) != 0) {
            fclose(f);
            return PF_TGA_ERR_READ;
        }
    }

    PFImage *img = pf_image_new(width, height);
    if (!img) {
        fclose(f);
        return PF_TGA_ERR_MEMORY;
    }

    const int top_origin = (descriptor & 0x20) != 0;
    const int right_origin = (descriptor & 0x10) != 0;
    const int total = width * height;
    int index = 0;

    if (image_type == 2) {
        while (index < total) {
            PFColor c;
            if (!read_pixel(f, bpp, &c)) {
                pf_image_free(img);
                fclose(f);
                return PF_TGA_ERR_READ;
            }
            int file_x = index % width;
            int file_y = index / width;
            int x = right_origin ? width - 1 - file_x : file_x;
            int y = top_origin ? file_y : height - 1 - file_y;
            pf_image_set(img, x, y, c);
            index++;
        }
    } else { /* RLE true colour, type 10 */
        while (index < total) {
            int packet = fgetc(f);
            if (packet == EOF) {
                pf_image_free(img);
                fclose(f);
                return PF_TGA_ERR_READ;
            }
            int count = (packet & 0x7F) + 1;
            if (index + count > total) {
                pf_image_free(img);
                fclose(f);
                return PF_TGA_ERR_FORMAT;
            }
            if (packet & 0x80) { /* run-length packet */
                PFColor c;
                if (!read_pixel(f, bpp, &c)) {
                    pf_image_free(img);
                    fclose(f);
                    return PF_TGA_ERR_READ;
                }
                for (int i = 0; i < count; i++) {
                    int file_x = index % width;
                    int file_y = index / width;
                    int x = right_origin ? width - 1 - file_x : file_x;
                    int y = top_origin ? file_y : height - 1 - file_y;
                    pf_image_set(img, x, y, c);
                    index++;
                }
            } else { /* raw packet */
                for (int i = 0; i < count; i++) {
                    PFColor c;
                    if (!read_pixel(f, bpp, &c)) {
                        pf_image_free(img);
                        fclose(f);
                        return PF_TGA_ERR_READ;
                    }
                    int file_x = index % width;
                    int file_y = index / width;
                    int x = right_origin ? width - 1 - file_x : file_x;
                    int y = top_origin ? file_y : height - 1 - file_y;
                    pf_image_set(img, x, y, c);
                    index++;
                }
            }
        }
    }

    if (ferror(f)) {
        pf_image_free(img);
        fclose(f);
        return PF_TGA_ERR_READ;
    }
    fclose(f);
    *out = img;
    return PF_TGA_OK;
}

PFTgaStatus pf_tga_save(const char *path, const PFImage *img) {
    if (!path || !img) {
        return PF_TGA_ERR_FORMAT;
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        return PF_TGA_ERR_OPEN;
    }

    unsigned char hdr[18] = {0};
    hdr[2] = 2; /* uncompressed true-colour */
    hdr[12] = (unsigned char)(img->w & 0xFF);
    hdr[13] = (unsigned char)((img->w >> 8) & 0xFF);
    hdr[14] = (unsigned char)(img->h & 0xFF);
    hdr[15] = (unsigned char)((img->h >> 8) & 0xFF);
    hdr[16] = 32;
    hdr[17] = 0x28; /* 8 alpha bits, top-left origin */

    if (!fwrite(hdr, 1, sizeof(hdr), f)) {
        fclose(f);
        return PF_TGA_ERR_WRITE;
    }
    for (int y = 0; y < img->h; y++) {
        for (int x = 0; x < img->w; x++) {
            PFColor c = img->px[(size_t)y * (size_t)img->w + (size_t)x];
            unsigned char bgra[4] = {c.b, c.g, c.r, c.a};
            if (!fwrite(bgra, 1, 4, f)) {
                fclose(f);
                return PF_TGA_ERR_WRITE;
            }
        }
    }
    if (fclose(f) != 0) {
        return PF_TGA_ERR_WRITE;
    }
    return PF_TGA_OK;
}
