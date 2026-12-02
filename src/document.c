/*
 * PXelementa - document/tab lifecycle, persistence and undo.
 */
#include "pf_document.h"

#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>

#include "pf_app.h"
#include "pf_canvas.h"
#include "pf_export.h"
#include "pf_png.h"
#include "pf_tga.h"
#include "pf_ui.h"

#define PF_UNDO_LIMIT 64

static int g_untitled_counter = 0;
static char *g_last_error = NULL;

const char *pf_document_last_error(void)
{
    return g_last_error ? g_last_error : "Unknown error";
}

static void set_error(const char *text)
{
    g_free(g_last_error);
    g_last_error = g_strdup(text ? text : "Unknown error");
}

static void snapshot_push(PFImage ***array, int *count, int *capacity, PFImage *image)
{
    if (*array == NULL) {
        *capacity = 0;
    }
    if (*count >= PF_UNDO_LIMIT) {
        pf_image_free((*array)[0]);
        memmove(*array, *array + 1, sizeof(PFImage *) * (size_t)(*count - 1));
        (*count)--;
    }
    if (*count == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 16;
        *array = g_realloc(*array, sizeof(PFImage *) * (size_t)*capacity);
    }
    (*array)[(*count)++] = image;
}

static PFImage *snapshot_pop(PFImage ***array, int *count)
{
    if (*count == 0)
        return NULL;
    return (*array)[--(*count)];
}

static void snapshots_clear(PFImage ***array, int *count, int *capacity)
{
    for (int i = 0; i < *count; i++)
        pf_image_free((*array)[i]);
    g_free(*array);
    *array = NULL;
    *count = 0;
    *capacity = 0;
}

const char *pf_document_basename(PFDocument *doc)
{
    if (!doc)
        return "";
    if (doc->path) {
        const char *slash = strrchr(doc->path, '/');
        return slash ? slash + 1 : doc->path;
    }
    return doc->title;
}

void pf_document_refresh_title(PFDocument *doc)
{
    if (!doc)
        return;
    char *label = g_strdup_printf("%s%s", doc->title, doc->dirty ? " •" : "");
    if (doc->tab_title)
        gtk_label_set_text(GTK_LABEL(doc->tab_title), label);
    if (doc->app && doc->app->active == doc)
        pf_ui_update_status(doc->app, NULL);
    g_free(label);
}

static void doc_attach_widgets(PFDocument *doc)
{
    doc->page = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(doc->page),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_name(doc->page, "canvas-scroll");
    gtk_widget_set_hexpand(doc->page, TRUE);
    gtk_widget_set_vexpand(doc->page, TRUE);

    doc->canvas = GTK_WIDGET(pf_canvas_new(doc->app, doc));
    gtk_container_add(GTK_CONTAINER(doc->page), doc->canvas);
    g_object_set_data(G_OBJECT(doc->page), "pf-doc", doc);
}

PFDocument *pf_document_new(PFApp *app, int w, int h)
{
    PFImage *image = pf_image_new(w, h);
    if (!image) {
        set_error("Not enough memory for a new canvas.");
        return NULL;
    }
    pf_image_fill(image, pf_color_rgba(0, 0, 0, 0));

    PFDocument *doc = g_new0(PFDocument, 1);
    doc->app = app;
    doc->image = image;
    doc->untitled_id = ++g_untitled_counter;
    doc->title = g_strdup_printf("untitled-%d", doc->untitled_id);
    doc->dirty = FALSE;
    doc_attach_widgets(doc);
    return doc;
}

PFDocument *pf_document_open(PFApp *app, const char *path)
{
    PFImage *image = NULL;
    PFTgaStatus status = pf_tga_load(path, &image);
    if (status != PF_TGA_OK) {
        set_error(pf_tga_status_string(status));
        return NULL;
    }

    PFDocument *doc = g_new0(PFDocument, 1);
    doc->app = app;
    doc->image = image;
    doc->path = g_strdup(path);
    doc->title = g_path_get_basename(path);
    doc->dirty = FALSE;
    char *dot = strrchr(doc->title, '.');
    if (dot && g_ascii_strcasecmp(dot, ".tga") == 0)
        *dot = '\0';
    doc_attach_widgets(doc);
    return doc;
}

static char *strip_known_extension(char *title)
{
    static const char *exts[] = {".tga", ".png", ".jpg", ".jpeg", ".webp"};
    if (!title)
        return title;
    char *dot = strrchr(title, '.');
    if (!dot)
        return title;
    for (size_t i = 0; i < G_N_ELEMENTS(exts); i++) {
        if (g_ascii_strcasecmp(dot, exts[i]) == 0) {
            *dot = '\0';
            break;
        }
    }
    return title;
}

PFDocument *pf_document_import(PFApp *app, const char *path)
{
    GError *error = NULL;
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file(path, &error);
    if (!pixbuf) {
        set_error(error ? error->message : "Could not decode the image.");
        g_clear_error(&error);
        return NULL;
    }

    int width = gdk_pixbuf_get_width(pixbuf);
    int height = gdk_pixbuf_get_height(pixbuf);
    if (!pf_image_size_ok(width, height)) {
        g_object_unref(pixbuf);
        set_error("Image dimensions must be between 1 and 512 pixels.");
        return NULL;
    }

    PFImage *image = pf_image_new(width, height);
    if (!image) {
        g_object_unref(pixbuf);
        set_error("Not enough memory for the imported image.");
        return NULL;
    }
    bool has_alpha = gdk_pixbuf_get_has_alpha(pixbuf) != 0;
    int channels = gdk_pixbuf_get_n_channels(pixbuf);
    int rowstride = gdk_pixbuf_get_rowstride(pixbuf);
    const guchar *pixels = gdk_pixbuf_read_pixels(pixbuf);
    for (int y = 0; y < height; y++) {
        const guchar *row = pixels + (size_t)y * (size_t)rowstride;
        for (int x = 0; x < width; x++) {
            const guchar *p = row + (size_t)x * (size_t)channels;
            PFColor color = pf_color_rgba(p[0], p[1], p[2],
                                          has_alpha && channels >= 4 ? p[3] : 255);
            pf_image_set(image, x, y, color);
        }
    }
    g_object_unref(pixbuf);

    PFDocument *doc = g_new0(PFDocument, 1);
    doc->app = app;
    doc->image = image;
    doc->path = NULL;
    doc->title = g_path_get_basename(path);
    strip_known_extension(doc->title);
    doc->dirty = TRUE;
    doc->untitled_id = ++g_untitled_counter;
    doc_attach_widgets(doc);
    return doc;
}

void pf_document_free(PFDocument *doc)
{
    if (!doc)
        return;
    if (doc->page)
        gtk_widget_destroy(doc->page);
    snapshots_clear(&doc->undo, &doc->undo_count, &doc->undo_cap);
    snapshots_clear(&doc->redo, &doc->redo_count, &doc->redo_cap);
    pf_document_selection_clear(doc);
    pf_image_free(doc->image);
    g_free(doc->path);
    g_free(doc->title);
    g_free(doc);
}

bool pf_document_selection_ensure(PFDocument *doc)
{
    if (!doc || !doc->image)
        return FALSE;
    size_t total = (size_t)doc->image->w * (size_t)doc->image->h;
    if (!doc->sel_mask)
        doc->sel_mask = g_try_new0(unsigned char, total);
    return doc->sel_mask != NULL;
}

void pf_document_selection_clear(PFDocument *doc)
{
    if (!doc)
        return;
    g_free(doc->sel_mask);
    doc->sel_mask = NULL;
    doc->sel_active = FALSE;
    doc->sel_x0 = doc->sel_y0 = doc->sel_x1 = doc->sel_y1 = 0;
}

bool pf_document_selection_contains(const PFDocument *doc, int x, int y)
{
    if (!doc || !doc->sel_active)
        return TRUE;
    if (!doc->image || x < 0 || y < 0 || x >= doc->image->w || y >= doc->image->h)
        return FALSE;
    if (doc->sel_mask)
        return doc->sel_mask[(size_t)y * (size_t)doc->image->w + (size_t)x] != 0;
    int x0 = MIN(doc->sel_x0, doc->sel_x1);
    int x1 = MAX(doc->sel_x0, doc->sel_x1);
    int y0 = MIN(doc->sel_y0, doc->sel_y1);
    int y1 = MAX(doc->sel_y0, doc->sel_y1);
    return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

void pf_document_push_undo(PFDocument *doc)
{
    if (!doc || !doc->image)
        return;
    snapshot_push(&doc->undo, &doc->undo_count, &doc->undo_cap,
                  pf_image_clone(doc->image));
    snapshots_clear(&doc->redo, &doc->redo_count, &doc->redo_cap);
}

void pf_document_mark_dirty(PFDocument *doc)
{
    if (!doc)
        return;
    doc->dirty = TRUE;
    pf_document_refresh_title(doc);
    if (doc->app)
        pf_app_update_actions(doc->app);
}

void pf_document_undo(PFDocument *doc)
{
    if (!doc || doc->undo_count == 0)
        return;
    PFImage *previous = snapshot_pop(&doc->undo, &doc->undo_count);
    pf_document_selection_clear(doc);
    snapshot_push(&doc->redo, &doc->redo_count, &doc->redo_cap, doc->image);
    doc->image = previous;
    pf_canvas_refresh(PF_CANVAS(doc->canvas));
    pf_ui_update_tab(doc);
    pf_document_mark_dirty(doc);
    pf_ui_update_status(doc->app, "Undo");
}

void pf_document_redo(PFDocument *doc)
{
    if (!doc || doc->redo_count == 0)
        return;
    PFImage *next = snapshot_pop(&doc->redo, &doc->redo_count);
    pf_document_selection_clear(doc);
    snapshot_push(&doc->undo, &doc->undo_count, &doc->undo_cap, doc->image);
    doc->image = next;
    pf_canvas_refresh(PF_CANVAS(doc->canvas));
    pf_ui_update_tab(doc);
    pf_document_mark_dirty(doc);
    pf_ui_update_status(doc->app, "Redo");
}

bool pf_document_save_to(PFDocument *doc, const char *path)
{
    if (!doc || !doc->image || !path) {
        set_error("Nothing to save.");
        return FALSE;
    }
    PFTgaStatus status = pf_tga_save(path, doc->image);
    if (status != PF_TGA_OK) {
        set_error(pf_tga_status_string(status));
        return FALSE;
    }
    g_free(doc->path);
    doc->path = g_strdup(path);
    g_free(doc->title);
    doc->title = g_path_get_basename(path);
    char *dot = strrchr(doc->title, '.');
    if (dot && g_ascii_strcasecmp(dot, ".tga") == 0)
        *dot = '\0';
    doc->dirty = FALSE;
    pf_document_refresh_title(doc);
    pf_ui_update_status(doc->app, "Saved project");
    return TRUE;
}

bool pf_document_save(PFDocument *doc)
{
    if (!doc)
        return FALSE;
    if (!doc->path) {
        set_error("This document has no file name yet.");
        return FALSE;
    }
    return pf_document_save_to(doc, doc->path);
}

bool pf_document_export_image(PFDocument *doc, const char *path,
                              const PFExportOptions *options)
{
    if (!doc || !doc->image || !path) {
        set_error("Nothing to export.");
        return FALSE;
    }
    if (!pf_export_image(doc->image, path, options)) {
        set_error(pf_export_last_error());
        return FALSE;
    }
    return TRUE;
}

bool pf_document_export_png(PFDocument *doc, const char *path)
{
    if (!doc || !doc->image || !path) {
        set_error("Nothing to export.");
        return FALSE;
    }
    PF_PngStatus status = pf_png_save(path, doc->image);
    if (status != PF_PNG_OK) {
        set_error(pf_png_last_error());
        return FALSE;
    }
    return TRUE;
}
