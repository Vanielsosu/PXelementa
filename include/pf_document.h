/*
 * PXelementa - one open image tab.
 */
#ifndef PF_DOCUMENT_H
#define PF_DOCUMENT_H

#include <gtk/gtk.h>
#include <stdbool.h>

#include "pf_export.h"
#include "pf_image.h"

typedef struct PFApp PFApp;

typedef struct PFDocument {
    PFApp *app;
    PFImage *image;
    char *path;  /* absolute or NULL for a never-saved document */
    char *title; /* tab title without dirty marker */
    bool dirty;
    int untitled_id;

    /* Active selection.  sel_mask is image->w * image->h bytes when non-NULL;
     * rectangular selections also fill it, so tools only need the mask. */
    bool sel_active;
    int sel_x0;
    int sel_y0;
    int sel_x1;
    int sel_y1;
    unsigned char *sel_mask;

    /* Undo / redo snapshots (full images; canvases are tiny). */
    PFImage **undo;
    int undo_count;
    int undo_cap;
    PFImage **redo;
    int redo_count;
    int redo_cap;

    /* Widgets, owned by the notebook. */
    GtkWidget *page;
    GtkWidget *canvas;
    GtkWidget *tab_label;
    GtkWidget *tab_title;
    GtkWidget *close_button;
} PFDocument;

PFDocument *pf_document_new(PFApp *app, int w, int h);
PFDocument *pf_document_open(PFApp *app, const char *path);
/* Import PNG/JPEG/WebP/TGA dropped onto the editor. TGA keeps its project
 * path; raster images become a new unsaved project. */
PFDocument *pf_document_import(PFApp *app, const char *path);
const char *pf_document_last_error(void);
void pf_document_free(PFDocument *doc);

bool pf_document_save_to(PFDocument *doc, const char *path);
bool pf_document_save(PFDocument *doc);
bool pf_document_export_png(PFDocument *doc, const char *path);
bool pf_document_export_image(PFDocument *doc, const char *path,
                              const PFExportOptions *options);

bool pf_document_selection_ensure(PFDocument *doc);
void pf_document_selection_clear(PFDocument *doc);
bool pf_document_selection_contains(const PFDocument *doc, int x, int y);

void pf_document_push_undo(PFDocument *doc);
void pf_document_undo(PFDocument *doc);
void pf_document_redo(PFDocument *doc);
void pf_document_mark_dirty(PFDocument *doc);
void pf_document_refresh_title(PFDocument *doc);

const char *pf_document_basename(PFDocument *doc);

#endif /* PF_DOCUMENT_H */
