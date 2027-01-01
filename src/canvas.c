/*
 * PXelementa - the zoomable, editable pixel grid.
 */
#include "pf_canvas.h"

#include <math.h>
#include <string.h>

#include "pf_app.h"
#include "pf_document.h"
#include "pf_i18n.h"
#include "pf_symmetry.h"
#include "pf_ui.h"

#define PF_ZOOM_MIN 1
#define PF_ZOOM_MAX 32

struct _PFCanvas {
    GtkDrawingArea parent_instance;
    PFApp *app;
    PFDocument *doc;
    int hover_x;
    int hover_y;
    gboolean drag;
    gboolean selecting;
    int last_x;
    int last_y;
    int sel_anchor_x;
    int sel_anchor_y;
};

G_DEFINE_TYPE(PFCanvas, pf_canvas, GTK_TYPE_DRAWING_AREA)

static gboolean canvas_to_pixel(PFCanvas *canvas, double wx, double wy, int *px, int *py)
{
    PFDocument *doc = canvas->doc;
    int zoom = canvas->app->zoom;
    if (!doc || !doc->image || zoom < 1)
        return FALSE;
    int x = (int)floor(wx / zoom);
    int y = (int)floor(wy / zoom);
    if (x < 0 || y < 0 || x >= doc->image->w || y >= doc->image->h)
        return FALSE;
    *px = x;
    *py = y;
    return TRUE;
}

static void brush_bounds(PFCanvas *canvas, int *offset, int *size)
{
    int n = canvas->app->brush_size;
    if (n < 1)
        n = 1;
    *size = n;
    *offset = -(n / 2);
}

static bool inside_selection(const PFDocument *doc, int x, int y)
{
    return pf_document_selection_contains(doc, x, y);
}

static void set_rect_selection(PFDocument *doc, int x0, int y0, int x1, int y1)
{
    if (!doc || !doc->image || !pf_document_selection_ensure(doc))
        return;
    size_t total = (size_t)doc->image->w * (size_t)doc->image->h;
    memset(doc->sel_mask, 0, total);
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= doc->image->w) x1 = doc->image->w - 1;
    if (y1 >= doc->image->h) y1 = doc->image->h - 1;
    for (int y = y0; y <= y1; y++) {
        memset(doc->sel_mask + (size_t)y * doc->image->w + x0, 1,
               (size_t)(x1 - x0 + 1));
    }
    doc->sel_x0 = x0;
    doc->sel_y0 = y0;
    doc->sel_x1 = x1;
    doc->sel_y1 = y1;
    doc->sel_active = TRUE;
}

static void selection_bounds(const PFDocument *doc, int *x0, int *y0, int *x1,
                             int *y1)
{
    *x0 = MIN(doc->sel_x0, doc->sel_x1);
    *x1 = MAX(doc->sel_x0, doc->sel_x1);
    *y0 = MIN(doc->sel_y0, doc->sel_y1);
    *y1 = MAX(doc->sel_y0, doc->sel_y1);
}

static void update_selection_status(PFCanvas *canvas)
{
    PFDocument *doc = canvas->doc;
    if (!doc || !doc->sel_active)
        return;
    int x0, y0, x1, y1;
    selection_bounds(doc, &x0, &y0, &x1, &y1);
    char *message = g_strdup_printf(pf_tr("Selection: %d x %d px"), x1 - x0 + 1,
                                    y1 - y0 + 1);
    pf_ui_update_status(canvas->app, message);
    g_free(message);
}

static void paint_brush(PFCanvas *canvas, int x, int y, PFColor color)
{
    PFDocument *doc = canvas->doc;
    if (!doc || !doc->image)
        return;
    int offset, size;
    brush_bounds(canvas, &offset, &size);
    unsigned int sym = canvas->app ? canvas->app->symmetry_mode : PF_SYM_NONE;
    for (int dy = 0; dy < size; dy++) {
        for (int dx = 0; dx < size; dx++) {
            int nx = x + offset + dx;
            int ny = y + offset + dy;
            int sx[4], sy[4];
            int count = pf_symmetry_points(sym, doc->image->w, doc->image->h,
                                           nx, ny, sx, sy);
            for (int i = 0; i < count; i++) {
                if (inside_selection(doc, sx[i], sy[i]))
                    pf_image_set(doc->image, sx[i], sy[i], color);
            }
        }
    }
}

static void paint_line(PFCanvas *canvas, int x0, int y0, int x1, int y1, PFColor color)
{
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        paint_brush(canvas, x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static void flood_fill(PFDocument *doc, int x, int y, PFColor replacement)
{
    PFImage *image = doc ? doc->image : NULL;
    if (!image || x < 0 || y < 0 || x >= image->w || y >= image->h)
        return;
    if (!inside_selection(doc, x, y))
        return;
    PFColor target = pf_image_get(image, x, y);
    if (pf_color_eq(target, replacement))
        return;

    size_t total = (size_t)image->w * (size_t)image->h;
    int *stack = g_new(int, total * 2);
    size_t top = 0;
    stack[top * 2 + 0] = x;
    stack[top * 2 + 1] = y;
    top++;

    while (top > 0) {
        top--;
        int cx = stack[top * 2 + 0];
        int cy = stack[top * 2 + 1];
        if (cx < 0 || cy < 0 || cx >= image->w || cy >= image->h)
            continue;
        if (!inside_selection(doc, cx, cy))
            continue;
        PFColor current = pf_image_get(image, cx, cy);
        if (!pf_color_eq(current, target))
            continue;
        pf_image_set(image, cx, cy, replacement);
        if (top + 4 > total) {
            /* Generous head-room; the visited test keeps this bounded. */
            stack = g_realloc(stack, sizeof(int) * (top + 4) * 2);
            total = top + 4;
        }
        stack[top * 2 + 0] = cx + 1;
        stack[top * 2 + 1] = cy;
        top++;
        stack[top * 2 + 0] = cx - 1;
        stack[top * 2 + 1] = cy;
        top++;
        stack[top * 2 + 0] = cx;
        stack[top * 2 + 1] = cy + 1;
        top++;
        stack[top * 2 + 0] = cx;
        stack[top * 2 + 1] = cy - 1;
        top++;
    }
    g_free(stack);
}

static void notify_modification(PFCanvas *canvas)
{
    PFDocument *doc = canvas->doc;
    if (!doc)
        return;
    pf_document_mark_dirty(doc);
    gtk_widget_queue_draw(GTK_WIDGET(canvas));
}

static gboolean on_button_press(GtkWidget *widget, GdkEventButton *event)
{
    PFCanvas *canvas = PF_CANVAS(widget);
    PFApp *app = canvas->app;
    PFDocument *doc = canvas->doc;
    int x, y;
    if (!doc || !doc->image || (event->button != 1 && event->button != 3))
        return FALSE;
    if (event->button == 3) {
        pf_ui_show_canvas_menu(app, event);
        return TRUE;
    }
    if (!canvas_to_pixel(canvas, event->x, event->y, &x, &y))
        return FALSE;

    gtk_widget_grab_focus(widget);

    if (app->tool == PF_TOOL_PICKER) {
        PFColor picked = pf_image_get(doc->image, x, y);
        pf_app_pick_color(app, picked, TRUE);
        return TRUE;
    }

    if (app->tool == PF_TOOL_WAND) {
        pf_app_smart_select(app, x, y);
        return TRUE;
    }

    if (app->tool == PF_TOOL_SELECT) {
        set_rect_selection(doc, x, y, x, y);
        canvas->selecting = TRUE;
        canvas->sel_anchor_x = x;
        canvas->sel_anchor_y = y;
        update_selection_status(canvas);
        gtk_widget_queue_draw(widget);
        return TRUE;
    }

    pf_document_push_undo(doc);
    canvas->drag = TRUE;
    canvas->last_x = x;
    canvas->last_y = y;

    if (app->tool == PF_TOOL_FILL) {
        int sx[4], sy[4];
        int count = pf_symmetry_points(app->symmetry_mode, doc->image->w,
                                       doc->image->h, x, y, sx, sy);
        for (int i = 0; i < count; i++)
            flood_fill(doc, sx[i], sy[i], app->primary);
        notify_modification(canvas);
        canvas->drag = FALSE;
        return TRUE;
    }

    PFColor color = app->tool == PF_TOOL_ERASER
                        ? pf_color_rgba(0, 0, 0, 0)
                        : app->primary;
    paint_brush(canvas, x, y, color);
    notify_modification(canvas);
    return TRUE;
}

static gboolean on_button_release(GtkWidget *widget, GdkEventButton *event)
{
    (void)event;
    PFCanvas *canvas = PF_CANVAS(widget);
    if (canvas->selecting) {
        canvas->selecting = FALSE;
        update_selection_status(canvas);
        gtk_widget_queue_draw(widget);
    }
    if (canvas->drag) {
        canvas->drag = FALSE;
        notify_modification(canvas);
    }
    return TRUE;
}

static gboolean on_motion(GtkWidget *widget, GdkEventMotion *event)
{
    PFCanvas *canvas = PF_CANVAS(widget);
    PFApp *app = canvas->app;
    PFDocument *doc = canvas->doc;
    if (!doc || !doc->image)
        return FALSE;
    int x, y;
    gboolean inside = canvas_to_pixel(canvas, event->x, event->y, &x, &y);
    int old_x = canvas->hover_x;
    int old_y = canvas->hover_y;
    if (inside) {
        canvas->hover_x = x;
        canvas->hover_y = y;
        pf_ui_update_cursor(app, x, y, TRUE);
        if (canvas->selecting) {
            set_rect_selection(doc, canvas->sel_anchor_x, canvas->sel_anchor_y,
                               x, y);
            update_selection_status(canvas);
            gtk_widget_queue_draw(widget);
            return TRUE;
        }
        if (canvas->drag) {
            PFColor color = app->tool == PF_TOOL_ERASER ||
                                    (event->state & GDK_BUTTON3_MASK)
                                ? pf_color_rgba(0, 0, 0, 0)
                                : app->primary;
            paint_line(canvas, canvas->last_x, canvas->last_y, x, y, color);
            canvas->last_x = x;
            canvas->last_y = y;
            pf_document_mark_dirty(doc);
            gtk_widget_queue_draw(widget);
            return TRUE;
        }
    } else {
        canvas->hover_x = -1;
        canvas->hover_y = -1;
        pf_ui_update_cursor(app, -1, -1, FALSE);
    }
    if (inside || old_x != canvas->hover_x || old_y != canvas->hover_y)
        gtk_widget_queue_draw(widget);
    return TRUE;
}

static gboolean on_leave(GtkWidget *widget, GdkEventCrossing *event)
{
    (void)event;
    PFCanvas *canvas = PF_CANVAS(widget);
    if (canvas->hover_x >= 0 || canvas->hover_y >= 0) {
        canvas->hover_x = -1;
        canvas->hover_y = -1;
        pf_ui_update_cursor(canvas->app, -1, -1, FALSE);
        gtk_widget_queue_draw(widget);
    }
    return FALSE;
}

static gboolean on_scroll(GtkWidget *widget, GdkEventScroll *event)
{
    PFCanvas *canvas = PF_CANVAS(widget);
    if (!(event->state & GDK_CONTROL_MASK))
        return FALSE;
    if (event->direction == GDK_SCROLL_UP || event->direction == GDK_SCROLL_LEFT) {
        pf_app_zoom_step(canvas->app, +1);
        return TRUE;
    }
    if (event->direction == GDK_SCROLL_DOWN || event->direction == GDK_SCROLL_RIGHT) {
        pf_app_zoom_step(canvas->app, -1);
        return TRUE;
    }
    return FALSE;
}

static PFColor checker_color(const char *hex, double fallback)
{
    bool ok = FALSE;
    PFColor c = pf_color_from_hex(hex, &ok);
    c.a = 255;
    if (!ok)
        c = pf_color_rgba((uint8_t)(fallback * 255), (uint8_t)(fallback * 255),
                          (uint8_t)(fallback * 255), 255);
    return c;
}

static gboolean on_draw(GtkWidget *widget, cairo_t *cr)
{
    PFCanvas *canvas = PF_CANVAS(widget);
    PFApp *app = canvas->app;
    PFDocument *doc = canvas->doc;

    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    cairo_set_source_rgb(cr, 0.07, 0.07, 0.085);
    cairo_paint(cr);

    if (!doc || !doc->image)
        return TRUE;

    PFImage *image = doc->image;
    int zoom = app->zoom < PF_ZOOM_MIN ? PF_ZOOM_MIN : app->zoom;
    int cw = image->w * zoom;
    int ch = image->h * zoom;

    cairo_save(cr);
    cairo_rectangle(cr, 0, 0, cw, ch);
    cairo_clip(cr);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);

    /* Transparency checkerboard. */
    PFColor light = checker_color(app->config.checker_light, 0.24);
    PFColor dark = checker_color(app->config.checker_dark, 0.14);
    const int tile = 8;
    for (int y = 0; y < ch; y += tile) {
        for (int x = 0; x < cw; x += tile) {
            bool is_light = (((x / tile) + (y / tile)) % 2) == 0;
            PFColor c = is_light ? light : dark;
            cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0, 1.0);
            cairo_rectangle(cr, x, y, MIN(tile, cw - x), MIN(tile, ch - y));
            cairo_fill(cr);
        }
    }

    /* Pixels. */
    for (int y = 0; y < image->h; y++) {
        for (int x = 0; x < image->w; x++) {
            PFColor c = pf_image_get(image, x, y);
            if (c.a == 0)
                continue;
            cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0,
                                  c.a / 255.0);
            cairo_rectangle(cr, x * zoom, y * zoom, zoom, zoom);
            cairo_fill(cr);
        }
    }

    cairo_set_antialias(cr, CAIRO_ANTIALIAS_DEFAULT);

    /* Grid. */
    if (app->show_grid && zoom >= 5) {
        cairo_set_line_width(cr, 1.0);
        for (int x = 1; x < image->w; x++) {
            double alpha = (x % 8 == 0) ? 0.26 : 0.10;
            cairo_set_source_rgba(cr, 1, 1, 1, alpha);
            cairo_move_to(cr, x * zoom + 0.5, 0);
            cairo_line_to(cr, x * zoom + 0.5, ch);
            cairo_stroke(cr);
        }
        for (int y = 1; y < image->h; y++) {
            double alpha = (y % 8 == 0) ? 0.26 : 0.10;
            cairo_set_source_rgba(cr, 1, 1, 1, alpha);
            cairo_move_to(cr, 0, y * zoom + 0.5);
            cairo_line_to(cr, cw, y * zoom + 0.5);
            cairo_stroke(cr);
        }
    }

    /* Symmetry guide lines (crisp cyan). */
    if (app->symmetry_mode != PF_SYM_NONE) {
        double dashes[2] = {5.0, 4.0};
        cairo_set_source_rgba(cr, 0.18, 0.88, 0.96, 0.88);
        cairo_set_line_width(cr, 1.5);
        cairo_set_dash(cr, dashes, 2, 0.0);
        if (app->symmetry_mode & PF_SYM_HORIZONTAL) {
            double cx = (cw / 2.0) + 0.5;
            cairo_move_to(cr, cx, 0);
            cairo_line_to(cr, cx, ch);
            cairo_stroke(cr);
        }
        if (app->symmetry_mode & PF_SYM_VERTICAL) {
            double cy = (ch / 2.0) + 0.5;
            cairo_move_to(cr, 0, cy);
            cairo_line_to(cr, cw, cy);
            cairo_stroke(cr);
        }
        cairo_set_dash(cr, NULL, 0, 0.0);
    }

    /* Brush cursor (and mirrored previews when symmetry is active). */
    if (canvas->hover_x >= 0 && canvas->hover_y >= 0) {
        int offset, size;
        brush_bounds(canvas, &offset, &size);
        cairo_set_line_width(cr, 1.0);
        for (int dy = 0; dy < size; dy++) {
            for (int dx = 0; dx < size; dx++) {
                int px = canvas->hover_x + offset + dx;
                int py = canvas->hover_y + offset + dy;
                int sx[4], sy[4];
                int count = pf_symmetry_points(app->symmetry_mode, image->w,
                                               image->h, px, py, sx, sy);
                for (int i = 0; i < count; i++) {
                    if (i == 0)
                        cairo_set_source_rgba(cr, 1.0, 0.82, 0.35, 0.95);
                    else
                        cairo_set_source_rgba(cr, 0.18, 0.88, 0.96, 0.75);
                    cairo_rectangle(cr, sx[i] * zoom + 0.5, sy[i] * zoom + 0.5,
                                    zoom - 1, zoom - 1);
                    cairo_stroke(cr);
                }
            }
        }
    }

    if (doc->sel_active) {
        int x0, y0, x1, y1;
        selection_bounds(doc, &x0, &y0, &x1, &y1);
        cairo_set_source_rgba(cr, 1.0, 0.82, 0.35, 1.0);
        if (doc->sel_mask) {
            for (int y = y0; y <= y1; y++) {
                for (int x = x0; x <= x1; x++) {
                    if (!pf_document_selection_contains(doc, x, y))
                        continue;
                    double px = x * zoom;
                    double py = y * zoom;
                    if (!pf_document_selection_contains(doc, x, y - 1)) {
                        cairo_rectangle(cr, px, py, zoom, 1);
                        cairo_fill(cr);
                    }
                    if (!pf_document_selection_contains(doc, x, y + 1)) {
                        cairo_rectangle(cr, px, py + zoom - 1, zoom, 1);
                        cairo_fill(cr);
                    }
                    if (!pf_document_selection_contains(doc, x - 1, y)) {
                        cairo_rectangle(cr, px, py, 1, zoom);
                        cairo_fill(cr);
                    }
                    if (!pf_document_selection_contains(doc, x + 1, y)) {
                        cairo_rectangle(cr, px + zoom - 1, py, 1, zoom);
                        cairo_fill(cr);
                    }
                }
            }
        } else {
            double dashes[2] = {4.0, 3.0};
            cairo_set_line_width(cr, 1.0);
            cairo_set_dash(cr, dashes, 2, 0);
            cairo_rectangle(cr, x0 * zoom + 0.5, y0 * zoom + 0.5,
                            (x1 - x0 + 1) * zoom - 1, (y1 - y0 + 1) * zoom - 1);
            cairo_stroke(cr);
            cairo_set_dash(cr, NULL, 0, 0);
        }
    }

    cairo_restore(cr);

    /* Frame. */
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.85);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, cw - 1, ch - 1);
    cairo_stroke(cr);

    return TRUE;
}

static void pf_canvas_class_init(PFCanvasClass *klass)
{
    GtkWidgetClass *widget_class = GTK_WIDGET_CLASS(klass);
    widget_class->draw = on_draw;
    widget_class->button_press_event = on_button_press;
    widget_class->button_release_event = on_button_release;
    widget_class->motion_notify_event = on_motion;
    widget_class->leave_notify_event = on_leave;
    widget_class->scroll_event = on_scroll;
}

static void pf_canvas_init(PFCanvas *canvas)
{
    canvas->hover_x = -1;
    canvas->hover_y = -1;
    canvas->selecting = FALSE;
    gtk_widget_add_events(GTK_WIDGET(canvas),
                          GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK |
                              GDK_POINTER_MOTION_MASK | GDK_LEAVE_NOTIFY_MASK |
                              GDK_SCROLL_MASK);
    gtk_widget_set_can_focus(GTK_WIDGET(canvas), TRUE);
}

PFCanvas *pf_canvas_new(PFApp *app, PFDocument *doc)
{
    PFCanvas *canvas = g_object_new(PF_TYPE_CANVAS, NULL);
    canvas->app = app;
    canvas->doc = doc;
    gtk_widget_set_hexpand(GTK_WIDGET(canvas), FALSE);
    gtk_widget_set_vexpand(GTK_WIDGET(canvas), FALSE);
    gtk_widget_set_halign(GTK_WIDGET(canvas), GTK_ALIGN_CENTER);
    gtk_widget_set_valign(GTK_WIDGET(canvas), GTK_ALIGN_CENTER);
    pf_canvas_update_layout(canvas);
    return canvas;
}

void pf_canvas_update_layout(PFCanvas *canvas)
{
    if (!canvas || !canvas->doc || !canvas->doc->image)
        return;
    int zoom = canvas->app->zoom;
    gtk_widget_set_size_request(GTK_WIDGET(canvas), canvas->doc->image->w * zoom,
                                canvas->doc->image->h * zoom);
    gtk_widget_queue_resize(GTK_WIDGET(canvas));
    gtk_widget_queue_draw(GTK_WIDGET(canvas));
}

void pf_canvas_refresh(PFCanvas *canvas)
{
    if (!canvas)
        return;
    gtk_widget_queue_draw(GTK_WIDGET(canvas));
}
