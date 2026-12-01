/*
 * PXelementa - colour books ("palettes").
 *
 * Every book is deliberately limited to at most 30 shades, which keeps
 * pixel-art pieces coherent and honours the classic 16..30 colour
 * constraint.  The list contains 17 built-in books plus up to six
 * user-defined books edited in the settings window.
 */
#ifndef PF_PALETTE_H
#define PF_PALETTE_H

#include "pf_image.h"

#define PF_PALETTE_MAX 32
#define PF_PALETTE_BUILTIN_COUNT 17
#define PF_PALETTE_CUSTOM_MAX 6

typedef struct {
    const char *name;
    const char *description;
    int count;
    PFColor colors[PF_PALETTE_MAX];
} PFPaletteBook;

extern const PFPaletteBook pf_palette_books[PF_PALETTE_BUILTIN_COUNT];
extern const int pf_palette_builtin_count;

/* Built-in books first, then custom books (when loaded). */
int pf_palette_book_count(void);
const PFPaletteBook *pf_palette_book_find(const char *name);
const PFPaletteBook *pf_palette_book_at(int index);
bool pf_palette_book_name_valid(const char *name);

/* Rebuild custom books from the flat config encoding:
 *   "Name=#RRGGBB,#RRGGBB;Other Name=#RRGGBB,..."
 * Invalid or empty entries are ignored.  At most PF_PALETTE_CUSTOM_MAX
 * books with 2..30 colours each are accepted. */
void pf_palette_set_custom(const char *encoded);

/* Validate a custom palette list; used before saving settings. */
bool pf_palette_custom_encoding_valid(const char *encoded);

#endif /* PF_PALETTE_H */
