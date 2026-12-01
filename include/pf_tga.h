/*
 * PXelementa - TGA project files.
 *
 * Projects are plain 32-bit uncompressed TGA files (with alpha), which is
 * the format the editor saves and opens.  The loader also understands
 * 24-bit files and run-length encoded (RLE) true-colour files, because
 * those are common in the wild.
 */
#ifndef PF_TGA_H
#define PF_TGA_H

#include "pf_image.h"

typedef enum {
    PF_TGA_OK = 0,
    PF_TGA_ERR_OPEN,
    PF_TGA_ERR_READ,
    PF_TGA_ERR_FORMAT,
    PF_TGA_ERR_UNSUPPORTED,
    PF_TGA_ERR_MEMORY,
    PF_TGA_ERR_WRITE,
} PFTgaStatus;

PFTgaStatus pf_tga_load(const char *path, PFImage **out);
PFTgaStatus pf_tga_save(const char *path, const PFImage *img);
const char *pf_tga_status_string(PFTgaStatus status);

#endif /* PF_TGA_H */
