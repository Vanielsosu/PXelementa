/*
 * PXelementa - mirror / symmetry coordinate helpers and canvas spec parser.
 */
#include "pf_symmetry.h"

#include <ctype.h>
#include <stdlib.h>

#include "pf_image.h"

static void append_unique(int x, int y, int w, int h,
                          int out_x[4], int out_y[4], int *count)
{
    if (x < 0 || y < 0 || x >= w || y >= h || *count >= 4)
        return;
    for (int i = 0; i < *count; i++) {
        if (out_x[i] == x && out_y[i] == y)
            return;
    }
    out_x[*count] = x;
    out_y[*count] = y;
    (*count)++;
}

int pf_symmetry_points(unsigned int mode, int w, int h, int x, int y,
                       int out_x[4], int out_y[4])
{
    if (!out_x || !out_y || w <= 0 || h <= 0)
        return 0;
    if (x < 0 || y < 0 || x >= w || y >= h)
        return 0;

    int count = 0;
    int mx = w - 1 - x;
    int my = h - 1 - y;

    append_unique(x, y, w, h, out_x, out_y, &count);
    if (mode & PF_SYM_HORIZONTAL)
        append_unique(mx, y, w, h, out_x, out_y, &count);
    if (mode & PF_SYM_VERTICAL)
        append_unique(x, my, w, h, out_x, out_y, &count);
    if ((mode & PF_SYM_RADIAL) == PF_SYM_RADIAL)
        append_unique(mx, my, w, h, out_x, out_y, &count);

    return count;
}

bool pf_parse_canvas_spec(const char *spec, int *out_w, int *out_h)
{
    if (!spec || !*spec || !out_w || !out_h)
        return false;

    const char *p = spec;
    while (*p == ' ' || *p == '\t')
        p++;
    if (!isdigit((unsigned char)*p))
        return false;

    char *end = NULL;
    long w = strtol(p, &end, 10);
    if (end == p)
        return false;

    long h = w;
    if (*end == 'x' || *end == 'X') {
        const char *hp = end + 1;
        if (!isdigit((unsigned char)*hp))
            return false;
        char *hend = NULL;
        h = strtol(hp, &hend, 10);
        if (hend == hp)
            return false;
        end = hend;
    }

    while (*end == ' ' || *end == '\t')
        end++;
    if (*end != '\0')
        return false;

    if (w < PF_MIN_CANVAS || h < PF_MIN_CANVAS ||
        w > PF_MAX_CANVAS || h > PF_MAX_CANVAS)
        return false;

    if (!pf_image_size_ok((int)w, (int)h))
        return false;

    *out_w = (int)w;
    *out_h = (int)h;
    return true;
}
