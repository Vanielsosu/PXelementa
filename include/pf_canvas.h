/*
 * PXelementa - pixel canvas widget.
 */
#ifndef PF_CANVAS_H
#define PF_CANVAS_H

#include <gtk/gtk.h>

typedef struct PFApp PFApp;
typedef struct PFDocument PFDocument;

#define PF_TYPE_CANVAS (pf_canvas_get_type())
G_DECLARE_FINAL_TYPE(PFCanvas, pf_canvas, PF, CANVAS, GtkDrawingArea)

PFCanvas *pf_canvas_new(PFApp *app, PFDocument *doc);
void pf_canvas_update_layout(PFCanvas *canvas);
void pf_canvas_refresh(PFCanvas *canvas);

#endif /* PF_CANVAS_H */
