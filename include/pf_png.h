/*
 * PXelementa - PNG export.
 */
#ifndef PF_PNG_H
#define PF_PNG_H

#include "pf_image.h"

typedef enum {
    PF_PNG_OK = 0,
    PF_PNG_ERR_OPEN,
    PF_PNG_ERR_ENCODE,
} PF_PngStatus;

PF_PngStatus pf_png_save(const char *path, const PFImage *img);
const char *pf_png_last_error(void);

#endif /* PF_PNG_H */
