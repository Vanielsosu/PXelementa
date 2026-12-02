/*
 * PXelementa - image export (PNG, JPEG, WebP).
 */
#ifndef PF_EXPORT_H
#define PF_EXPORT_H

#include <stdbool.h>

#include "pf_image.h"

#define PF_EXPORT_MAX_DIM 4096

typedef enum {
    PF_EXPORT_PNG = 0,
    PF_EXPORT_JPEG,
    PF_EXPORT_WEBP,
} PFExportFormat;

typedef struct {
    PFExportFormat format;
    int quality;    /* 1..100; PNG maps this to a compression level */
    bool lossless;  /* WebP only */
} PFExportOptions;

/* Guess a format from a file extension (".png", ".jpg", ".webp"). */
bool pf_export_format_from_path(const char *path, PFExportFormat *format);
const char *pf_export_format_extension(PFExportFormat format);
const char *pf_export_format_label(PFExportFormat format);
const char *pf_export_format_filter(PFExportFormat format);

bool pf_export_image(const PFImage *img, const char *path,
                     const PFExportOptions *options);
const char *pf_export_last_error(void);

#endif /* PF_EXPORT_H */
