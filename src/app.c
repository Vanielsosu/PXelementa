/*
 * PXelementa - application object, actions and document management.
 */
#include "pf_app.h"

#include <glib/gstdio.h>
#include <string.h>
#include <sys/stat.h>

#include "pf_canvas.h"
#include "pf_config.h"
#include "pf_document.h"
#include "pf_hotkeys.h"
#include "pf_i18n.h"
#include "pf_palette.h"
#include "pf_ui.h"

PFApp *pf_app = NULL;

static void action_new(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_open(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_save(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_save_as(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_export(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_undo(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_redo(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_zoom_in(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_zoom_out(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_settings(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_close_tab(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_select_all(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_select_all(data);
}

static void action_select_none(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_clear_selection(data);
}

static void action_fill_selection(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_fill_selection(data);
}

static void action_crop(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_crop_selection(data);
}

static void action_fill_selection_color(GSimpleAction *action,
                                        GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_ui_fill_selection_dialog(data);
}

static void action_noise(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_generate_noise(data);
}

static void action_shortcuts(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_about(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_quit(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_select_all(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_select_none(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_fill_selection(GSimpleAction *action, GVariant *parameter, gpointer data);
static void action_noise(GSimpleAction *action, GVariant *parameter, gpointer data);
static gboolean on_config_poll(gpointer data);
static gboolean on_delete_event(GtkWidget *widget, GdkEvent *event, gpointer data);
static void on_window_destroy(GtkWidget *widget, gpointer data);
static gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data);
static void install_accelerators(PFApp *app);
static void on_settings_child_exit(GPid pid, gint status, gpointer data);

static const GActionEntry app_entries[] = {
    {"new", action_new, NULL, NULL, NULL, {0}},
    {"open", action_open, NULL, NULL, NULL, {0}},
    {"save", action_save, NULL, NULL, NULL, {0}},
    {"save-as", action_save_as, NULL, NULL, NULL, {0}},
    {"export", action_export, NULL, NULL, NULL, {0}},
    {"undo", action_undo, NULL, NULL, NULL, {0}},
    {"redo", action_redo, NULL, NULL, NULL, {0}},
    {"zoom-in", action_zoom_in, NULL, NULL, NULL, {0}},
    {"zoom-out", action_zoom_out, NULL, NULL, NULL, {0}},
    {"settings", action_settings, NULL, NULL, NULL, {0}},
    {"close-tab", action_close_tab, NULL, NULL, NULL, {0}},
    {"select-all", action_select_all, NULL, NULL, NULL, {0}},
    {"select-none", action_select_none, NULL, NULL, NULL, {0}},
    {"fill-selection", action_fill_selection, NULL, NULL, NULL, {0}},
    {"fill-selection-color", action_fill_selection_color, NULL, NULL, NULL, {0}},
    {"crop", action_crop, NULL, NULL, NULL, {0}},
    {"noise", action_noise, NULL, NULL, NULL, {0}},
    {"shortcuts", action_shortcuts, NULL, NULL, NULL, {0}},
    {"about", action_about, NULL, NULL, NULL, {0}},
    {"quit", action_quit, NULL, NULL, NULL, {0}},
};

static PFColor first_palette_color(const char *book_name)
{
    const PFPaletteBook *book = pf_palette_book_find(book_name);
    if (!book)
        book = pf_palette_book_at(0);
    if (book && book->count > 0)
        return book->colors[0];
    return pf_color_rgba(255, 255, 255, 255);
}

static char *find_settings_command(void)
{
    const char *env = g_getenv("PXELEMENTA_SETTINGS");
    if (env && *env)
        return g_strdup(env);

    char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (!exe)
        exe = g_strdup(g_get_prgname());
    char *dir = g_path_get_dirname(exe);
    char *candidates[8];
    int count = 0;
    candidates[count++] = g_build_filename(dir, "pxelementa-settings", NULL);
    candidates[count++] =
        g_build_filename(dir, "settings", "pxelementa-settings", NULL);
    candidates[count++] = g_build_filename(dir, "..", "settings", "pxelementa-settings",
                                           NULL);
    candidates[count++] = g_build_filename(
        dir, "..", "settings", "bin", "Release", "net10.0", "pxelementa-settings", NULL);
    candidates[count++] = g_build_filename(
        dir, "..", "settings", "bin", "Debug", "net10.0", "pxelementa-settings", NULL);
    candidates[count++] =
        g_build_filename(dir, "..", "settings", "publish", "pxelementa-settings", NULL);

    char *found = NULL;
    for (int i = 0; i < count; i++) {
        if (g_file_test(candidates[i], G_FILE_TEST_IS_EXECUTABLE)) {
            found = g_strdup(candidates[i]);
            break;
        }
    }
    for (int i = 0; i < count; i++)
        g_free(candidates[i]);
    g_free(dir);
    g_free(exe);

    if (!found)
        found = g_find_program_in_path("pxelementa-settings");
    return found;
}

static void refresh_all_canvases(PFApp *app)
{
    if (!app->notebook)
        return;
    int pages = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    for (int i = 0; i < pages; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        PFDocument *doc = g_object_get_data(G_OBJECT(page), "pf-doc");
        if (doc && doc->canvas)
            pf_canvas_refresh(PF_CANVAS(doc->canvas));
    }
}

PFApp *pf_app_create(void)
{
    PFApp *app = g_new0(PFApp, 1);
    pf_app = app;

    pf_config_defaults(&app->config);
    pf_config_load(&app->config);
    pf_config_clamp(&app->config);
    pf_i18n_set_language(app->config.language);
    pf_output_dir_ensure();

    app->primary = first_palette_color(app->config.palette_book);
    app->secondary = pf_color_rgba(255, 255, 255, 255);
    app->brush_size = app->config.default_brush;
    app->tool = PF_TOOL_PENCIL;
    app->zoom = app->config.zoom;
    app->show_grid = app->config.show_grid;
    app->settings_cmd = find_settings_command();

    struct stat st;
    if (g_stat(pf_config_path(), &st) == 0)
        app->config_mtime = st.st_mtime;

    return app;
}

static void install_accelerators(PFApp *app)
{
    GtkApplication *gtk_app = app->application;
    if (!gtk_app)
        return;
    for (int i = 0; i < PF_HOTKEY_COUNT; i++) {
        char action[64];
        snprintf(action, sizeof(action), "app.%s", pf_hotkeys[i].action);
        const char *human = pf_hotkey_lookup(app->config.hotkeys,
                                             pf_hotkeys[i].action);
        char accelerator[96];
        const char *accels[2] = {NULL, NULL};
        if (human && *human && pf_hotkey_to_gtk(human, accelerator,
                                                sizeof(accelerator))) {
            accels[0] = accelerator;
        }
        gtk_application_set_accels_for_action(gtk_app, action, accels);
    }
}

static void on_drag_data_received(GtkWidget *widget, GdkDragContext *context,
                                  gint x, gint y, GtkSelectionData *data,
                                  guint info, guint time, gpointer user_data)
{
    (void)widget;
    (void)x;
    (void)y;
    (void)info;
    PFApp *app = user_data;
    gchar **uris = gtk_selection_data_get_uris(data);
    bool accepted = FALSE;
    if (uris) {
        for (int i = 0; uris[i]; i++) {
            char *path = g_filename_from_uri(uris[i], NULL, NULL);
            if (!path)
                continue;
            pf_app_open_any(app, path);
            accepted = TRUE;
            g_free(path);
        }
        g_strfreev(uris);
    }
    gtk_drag_finish(context, accepted, FALSE, time);
}

void pf_app_startup_ui(PFApp *app, GtkApplication *gtk_app)
{
    app->application = gtk_app;
    pf_ui_build(app);
    g_action_map_add_action_entries(G_ACTION_MAP(gtk_app), app_entries,
                                    G_N_ELEMENTS(app_entries), app);
    install_accelerators(app);

    static const GtkTargetEntry drop_targets[] = {
        {"text/uri-list", 0, 0},
    };
    gtk_drag_dest_set(app->window, GTK_DEST_DEFAULT_ALL, drop_targets, 1,
                      GDK_ACTION_COPY);
    g_signal_connect(app->window, "drag-data-received",
                     G_CALLBACK(on_drag_data_received), app);

    g_signal_connect(app->window, "delete-event", G_CALLBACK(on_delete_event), app);
    g_signal_connect(app->window, "key-press-event", G_CALLBACK(on_key_press), app);
    g_signal_connect(app->window, "destroy", G_CALLBACK(on_window_destroy), app);

    app->config_poll_id = g_timeout_add(800, on_config_poll, app);
}

void pf_app_free(PFApp *app)
{
    if (!app)
        return;
    if (app->config_poll_id) {
        g_source_remove(app->config_poll_id);
        app->config_poll_id = 0;
    }
    if (app->settings_watch_id) {
        g_source_remove(app->settings_watch_id);
        app->settings_watch_id = 0;
    }
    g_free(app->settings_cmd);
    g_free(app);
    if (pf_app == app)
        pf_app = NULL;
}

void pf_app_apply_config(PFApp *app)
{
    if (!app)
        return;
    pf_config_clamp(&app->config);
    pf_i18n_set_language(app->config.language);
    install_accelerators(app);
    app->brush_size = app->config.default_brush;
    app->zoom = app->config.zoom;
    app->show_grid = app->config.show_grid;
    if (app->window) {
        pf_ui_retranslate(app);
        pf_ui_refresh_palette(app);
        pf_ui_refresh_color(app);
        pf_ui_update_actions(app);
        refresh_all_canvases(app);
    }
}

void pf_app_reload_config(PFApp *app)
{
    if (!app || app->quitting)
        return;
    PFConfig fresh;
    pf_config_defaults(&fresh);
    if (!pf_config_load(&fresh)) {
        return;
    }
    pf_config_clamp(&fresh);
    app->config = fresh;
    pf_app_apply_config(app);
    pf_ui_update_status(app, pf_tr("Settings reloaded from the settings window"));
}

void pf_app_set_active(PFApp *app, PFDocument *doc)
{
    if (!app || app->active == doc)
        return;
    app->active = doc;
    if (doc && doc->page && app->notebook) {
        int page = gtk_notebook_page_num(GTK_NOTEBOOK(app->notebook), doc->page);
        if (page >= 0)
            gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), page);
    }
    pf_ui_update_actions(app);
    pf_ui_update_status(app, NULL);
}

void pf_app_set_tool(PFApp *app, PFTool tool)
{
    if (!app || tool < 0 || tool >= PF_TOOL_COUNT)
        return;
    app->tool = tool;
    pf_ui_update_actions(app);
    const char *name = tool == PF_TOOL_PENCIL   ? pf_tr("Pencil")
                       : tool == PF_TOOL_ERASER ? pf_tr("Eraser")
                       : tool == PF_TOOL_FILL   ? pf_tr("Fill")
                       : tool == PF_TOOL_PICKER ? pf_tr("Colour picker")
                       : tool == PF_TOOL_SELECT ? pf_tr("Select")
                                                : pf_tr("Wand");
    char *message = g_strdup_printf(pf_tr("%s tool selected"), name);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_set_zoom(PFApp *app, int zoom)
{
    if (!app)
        return;
    if (zoom < 1)
        zoom = 1;
    if (zoom > 32)
        zoom = 32;
    if (zoom == app->zoom)
        return;
    app->zoom = zoom;
    pf_ui_update_zoom(app);
    char *message = g_strdup_printf(pf_tr("Zoom: %d%%"), zoom * 100);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_zoom_step(PFApp *app, int direction)
{
    static const int steps[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};
    int count = (int)(sizeof(steps) / sizeof(steps[0]));
    int index = 0;
    for (int i = 0; i < count; i++) {
        if (steps[i] <= app->zoom)
            index = i;
    }
    int next = index + direction;
    if (next < 0)
        next = 0;
    if (next >= count)
        next = count - 1;
    pf_app_set_zoom(app, steps[next]);
}

void pf_app_toggle_grid(PFApp *app)
{
    if (!app)
        return;
    app->show_grid = !app->show_grid;
    pf_ui_update_actions(app);
    refresh_all_canvases(app);
    pf_ui_update_status(app, app->show_grid ? pf_tr("Grid on") : pf_tr("Grid off"));
}

void pf_app_select_all(PFApp *app)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image)
        return;
    if (!pf_document_selection_ensure(doc))
        return;
    memset(doc->sel_mask, 1, (size_t)doc->image->w * (size_t)doc->image->h);
    doc->sel_active = TRUE;
    doc->sel_x0 = 0;
    doc->sel_y0 = 0;
    doc->sel_x1 = doc->image->w - 1;
    doc->sel_y1 = doc->image->h - 1;
    if (doc->canvas)
        pf_canvas_refresh(PF_CANVAS(doc->canvas));
    char *message = g_strdup_printf(pf_tr("Selection: %d x %d px"), doc->image->w,
                                    doc->image->h);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_clear_selection(PFApp *app)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->sel_active)
        return;
    pf_document_selection_clear(doc);
    if (doc->canvas)
        pf_canvas_refresh(PF_CANVAS(doc->canvas));
    pf_ui_update_status(app, pf_tr("Selection cleared"));
}

static bool smart_color_matches(PFColor a, PFColor b) {
    /* The wand selects the whole connected drawing, not one flat colour:
     * opaque art pixels belong to the object, transparent pixels to the
     * background. */
    if (b.a == 0)
        return a.a == 0;
    return a.a > 0;
}

void pf_app_crop_selection(PFApp *app)
{
    if (!app || !app->active || !app->active->sel_active)
        return;
    PFDocument *doc = app->active;
    int x0 = MIN(doc->sel_x0, doc->sel_x1);
    int y0 = MIN(doc->sel_y0, doc->sel_y1);
    int x1 = MAX(doc->sel_x0, doc->sel_x1);
    int y1 = MAX(doc->sel_y0, doc->sel_y1);
    int w = x1 - x0 + 1;
    int h = y1 - y0 + 1;
    if (w < 1 || h < 1 || !doc->image) {
        pf_app_clear_selection(app);
        return;
    }
    if (w == doc->image->w && h == doc->image->h) {
        pf_app_clear_selection(app);
        pf_ui_update_status(app, pf_tr("Selection covers the whole canvas"));
        return;
    }
    PFImage *crop = pf_image_crop(doc->image, x0, y0, w, h);
    if (!crop) {
        pf_ui_error(app, pf_tr("Could not crop the image"),
                    pf_tr("The selected area could not be copied."));
        return;
    }
    pf_document_push_undo(doc);
    pf_document_selection_clear(doc);
    pf_image_free(doc->image);
    doc->image = crop;
    pf_document_mark_dirty(doc);
    if (doc->canvas)
        pf_canvas_update_layout(PF_CANVAS(doc->canvas));
    pf_canvas_refresh(PF_CANVAS(doc->canvas));
    char *message = g_strdup_printf(pf_tr("Cropped to %d x %d px"), w, h);
    pf_ui_update_status(app, message);
    g_free(message);
    pf_app_update_actions(app);
}

void pf_app_smart_select(PFApp *app, int x, int y)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image)
        return;
    PFImage *image = doc->image;
    if (x < 0 || y < 0 || x >= image->w || y >= image->h)
        return;
    PFColor target = pf_image_get(image, x, y);
    int total = image->w * image->h;
    unsigned char *seen = g_new0(unsigned char, (gsize)total);
    int *queue = g_new(int, (gsize)total);
    int head = 0;
    int tail = 0;
    int start = y * image->w + x;
    queue[tail++] = start;
    seen[start] = 1;
    int min_x = x;
    int max_x = x;
    int min_y = y;
    int max_y = y;
    int count = 0;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    while (head < tail) {
        int index = queue[head++];
        int px = index % image->w;
        int py = index / image->w;
        count++;
        if (px < min_x) min_x = px;
        if (px > max_x) max_x = px;
        if (py < min_y) min_y = py;
        if (py > max_y) max_y = py;
        for (int i = 0; i < 4; i++) {
            int nx = px + dx[i];
            int ny = py + dy[i];
            if (nx < 0 || ny < 0 || nx >= image->w || ny >= image->h)
                continue;
            int next = ny * image->w + nx;
            if (seen[next])
                continue;
            if (!smart_color_matches(pf_image_get(image, nx, ny), target))
                continue;
            seen[next] = 1;
            queue[tail++] = next;
        }
    }
    if (count <= 0) {
        g_free(queue);
        g_free(seen);
        return;
    }
    if (!pf_document_selection_ensure(doc)) {
        g_free(queue);
        g_free(seen);
        return;
    }
    memset(doc->sel_mask, 0, (size_t)total);
    for (int i = 0; i < total; i++) {
        if (seen[i])
            doc->sel_mask[i] = 1;
    }
    g_free(queue);
    g_free(seen);
    doc->sel_active = TRUE;
    doc->sel_x0 = min_x;
    doc->sel_y0 = min_y;
    doc->sel_x1 = max_x;
    doc->sel_y1 = max_y;
    if (doc->canvas)
        pf_canvas_refresh(PF_CANVAS(doc->canvas));
    char *message = g_strdup_printf(pf_tr("Smart selection: %d px"), count);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_fill_selection_with_color(PFApp *app, PFColor color)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image || !doc->sel_active) {
        if (app)
            pf_ui_update_status(app, pf_tr("Select an area first (S or Ctrl+A)"));
        return;
    }
    color.a = 255;
    pf_document_push_undo(doc);
    int count = 0;
    for (int y = 0; y < doc->image->h; y++) {
        for (int x = 0; x < doc->image->w; x++) {
            if (!pf_document_selection_contains(doc, x, y))
                continue;
            pf_image_set(doc->image, x, y, color);
            count++;
        }
    }
    pf_document_mark_dirty(doc);
    if (doc->canvas)
        pf_canvas_refresh(PF_CANVAS(doc->canvas));
    pf_ui_update_actions(app);
    char hex[10];
    pf_color_to_hex(color, hex);
    char *message = g_strdup_printf(pf_tr("Filled %d px with %s"), count, hex);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_fill_selection(PFApp *app)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image || !doc->sel_active) {
        if (app)
            pf_ui_update_status(app, pf_tr("Select an area first (S or Ctrl+A)"));
        return;
    }
    pf_document_push_undo(doc);
    PFColor fill = app->primary;
    fill.a = 255;
    int count = 0;
    for (int y = 0; y < doc->image->h; y++) {
        for (int x = 0; x < doc->image->w; x++) {
            if (!pf_document_selection_contains(doc, x, y))
                continue;
            pf_image_set(doc->image, x, y, fill);
            count++;
        }
    }
    pf_document_mark_dirty(doc);
    if (doc->canvas)
        pf_canvas_refresh(PF_CANVAS(doc->canvas));
    pf_ui_update_actions(app);
    char *message = g_strdup_printf(pf_tr("Filled %d px"), count);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_generate_noise(PFApp *app)
{
    if (app)
        pf_ui_noise_dialog(app);
}

void pf_app_set_palette_book(PFApp *app, const char *name)
{
    if (!app || !name)
        return;
    const PFPaletteBook *book = pf_palette_book_find(name);
    if (!book)
        return;
    g_strlcpy(app->config.palette_book, book->name,
              sizeof(app->config.palette_book));
    pf_ui_refresh_palette(app);
    char *message = g_strdup_printf(pf_tr("Palette: %s (%d shades)"), book->name,
                                    book->count);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_select_color(PFApp *app, PFColor color)
{
    if (!app)
        return;
    app->primary = color;
    pf_ui_refresh_color(app);
    char hex[16];
    pf_color_to_hex(color, hex);
    char *message = g_strdup_printf(pf_tr("Primary colour %s"), hex);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_pick_color(PFApp *app, PFColor color, bool from_canvas)
{
    if (!app)
        return;
    app->primary = color;
    pf_ui_refresh_color(app);
    if (color.a == 0) {
        pf_ui_update_status(
            app, pf_tr("Picked a transparent pixel (draw with it to erase)"));
        return;
    }
    char hex[16];
    pf_color_to_hex(color, hex);
    char *message = g_strdup_printf(pf_tr("Picked %s%s"), hex,
                                    from_canvas ? pf_tr(" from the canvas") : "");
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_update_actions(PFApp *app)
{
    pf_ui_update_actions(app);
}

void pf_app_notify_modified(PFApp *app)
{
    if (!app || !app->active)
        return;
    pf_document_mark_dirty(app->active);
    pf_ui_update_actions(app);
}

void pf_app_new_document(PFApp *app, int w, int h)
{
    PFDocument *doc = pf_document_new(app, w, h);
    if (!doc) {
        pf_ui_error(app, pf_tr("Could not create canvas"), pf_document_last_error());
        return;
    }
    pf_ui_attach_document(app, doc);
    pf_app_set_active(app, doc);
    char *message = g_strdup_printf(pf_tr("New %d x %d canvas"), w, h);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_import_image(PFApp *app, const char *path)
{
    if (!app || !path)
        return;
    PFDocument *doc = pf_document_import(app, path);
    if (!doc) {
        pf_ui_error(app, pf_tr("Could not import image"), pf_document_last_error());
        return;
    }
    pf_ui_attach_document(app, doc);
    pf_app_set_active(app, doc);
    char *message = g_strdup_printf(pf_tr("Imported %s"), path);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_open_any(PFApp *app, const char *path)
{
    if (!app || !path)
        return;
    const char *dot = strrchr(path, '.');
    if (dot && g_ascii_strcasecmp(dot, ".tga") == 0) {
        pf_app_open_path(app, path);
    } else {
        pf_app_import_image(app, path);
    }
}

void pf_app_open_path(PFApp *app, const char *path)
{
    if (!path || !*path)
        return;
    PFDocument *doc = pf_document_open(app, path);
    if (!doc) {
        pf_ui_error(app, pf_tr("Could not open project"), pf_document_last_error());
        return;
    }
    pf_ui_attach_document(app, doc);
    pf_app_set_active(app, doc);
    char *message = g_strdup_printf(pf_tr("Opened %s"), path);
    pf_ui_update_status(app, message);
    g_free(message);
}

void pf_app_close_document(PFApp *app, PFDocument *doc)
{
    if (!app || !doc)
        return;
    if (doc->dirty) {
        if (!pf_ui_prompt_discard(app, doc))
            return;
    }
    int page = gtk_notebook_page_num(GTK_NOTEBOOK(app->notebook), doc->page);
    if (page < 0)
        return;
    if (app->active == doc)
        app->active = NULL;
    GtkWidget *page_widget = doc->page;
    doc->page = NULL;
    gtk_notebook_remove_page(GTK_NOTEBOOK(app->notebook), page);
    (void)page_widget;
    pf_document_free(doc);

    int pages = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    bool any_doc = FALSE;
    PFDocument *new_active = NULL;
    for (int i = 0; i < pages; i++) {
        GtkWidget *widget = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        PFDocument *candidate = g_object_get_data(G_OBJECT(widget), "pf-doc");
        if (candidate) {
            any_doc = TRUE;
            if (i == gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook)))
                new_active = candidate;
        }
    }
    if (!any_doc) {
        app->active = NULL;
        pf_ui_show_welcome(app);
        pf_ui_update_actions(app);
        pf_ui_update_status(app, NULL);
    } else {
        pf_app_set_active(app, new_active);
        pf_ui_update_actions(app);
    }
}

bool pf_app_save_active(PFApp *app, bool force_dialog)
{
    if (!app || !app->active)
        return FALSE;
    bool ok = force_dialog ? pf_ui_save_as_dialog(app, app->active)
                           : pf_ui_save_dialog(app, app->active);
    if (ok)
        pf_ui_update_actions(app);
    return ok;
}

bool pf_app_export_active(PFApp *app)
{
    if (!app || !app->active)
        return FALSE;
    return pf_ui_export_dialog(app, app->active);
}

static void save_window_state(PFApp *app)
{
    if (!app->window)
        return;
    int width = 0, height = 0;
    gtk_window_get_size(GTK_WINDOW(app->window), &width, &height);
    if (width > 400 && height > 300) {
        app->config.window_width = width;
        app->config.window_height = height;
    }
    app->config.zoom = app->zoom;
    app->config.show_grid = app->show_grid;
    pf_config_save(&app->config);
    struct stat st;
    if (g_stat(pf_config_path(), &st) == 0)
        app->config_mtime = st.st_mtime;
}

void pf_app_quit(PFApp *app)
{
    if (!app || app->quitting)
        return;
    int pages = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    for (int i = 0; i < pages; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        PFDocument *doc = g_object_get_data(G_OBJECT(page), "pf-doc");
        if (doc && doc->dirty) {
            if (!pf_ui_prompt_discard(app, doc))
                return;
        }
    }
    app->quitting = TRUE;
    if (app->config_poll_id) {
        g_source_remove(app->config_poll_id);
        app->config_poll_id = 0;
    }
    save_window_state(app);
    gtk_widget_destroy(app->window);
}

void pf_app_open_settings(PFApp *app)
{
    if (!app)
        return;
    if (app->settings_pid > 0) {
        pf_ui_update_status(app, pf_tr("The settings window is already open"));
        return;
    }
    if (!app->settings_cmd || !*app->settings_cmd) {
        gtk_widget_set_sensitive(app->settings_button, TRUE);
        pf_ui_error(
            app, pf_tr("Settings window not found"),
            pf_tr("The settings application could not be located.\n\nBuild it with "
                  "./build.sh settings (or dotnet build settings), or set the "
                  "PXELEMENTA_SETTINGS environment variable to its command line."));
        return;
    }

    int argc = 0;
    char **argv = NULL;
    GError *error = NULL;
    if (!g_shell_parse_argv(app->settings_cmd, &argc, &argv, &error)) {
        pf_ui_error(app, pf_tr("Settings window could not start"),
                    error ? error->message : pf_tr("Invalid command line"));
        g_clear_error(&error);
        return;
    }

    gboolean spawned = g_spawn_async(
        NULL, argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, NULL,
        NULL, &app->settings_pid, &error);
    g_strfreev(argv);
    if (!spawned) {
        app->settings_pid = 0;
        pf_ui_error(app, pf_tr("Settings window could not start"),
                    error ? error->message : pf_tr("Unknown error"));
        g_clear_error(&error);
        return;
    }
    app->settings_watch_id =
        g_child_watch_add(app->settings_pid, on_settings_child_exit, app);
    gtk_widget_set_sensitive(app->settings_button, FALSE);
    pf_ui_update_status(app, pf_tr("Settings window opened - changes are applied live"));
}

static void on_settings_child_exit(GPid pid, gint status, gpointer data)
{
    (void)status;
    PFApp *app = data;
    g_spawn_close_pid(pid);
    app->settings_pid = 0;
    app->settings_watch_id = 0;
    if (app->settings_button)
        gtk_widget_set_sensitive(app->settings_button, TRUE);
    pf_ui_update_status(app, pf_tr("Settings window closed"));
    pf_app_reload_config(app);
}

static gboolean on_config_poll(gpointer data)
{
    PFApp *app = data;
    if (!app || app->quitting)
        return G_SOURCE_REMOVE;
    struct stat st;
    if (g_stat(pf_config_path(), &st) != 0)
        return G_SOURCE_CONTINUE;
    if (st.st_mtime != app->config_mtime) {
        app->config_mtime = st.st_mtime;
        pf_app_reload_config(app);
    }
    return G_SOURCE_CONTINUE;
}

static gboolean on_delete_event(GtkWidget *widget, GdkEvent *event, gpointer data)
{
    (void)widget;
    (void)event;
    pf_app_quit(data);
    return TRUE;
}

static void on_window_destroy(GtkWidget *widget, gpointer data)
{
    (void)widget;
    PFApp *app = data;
    if (app->config_poll_id) {
        g_source_remove(app->config_poll_id);
        app->config_poll_id = 0;
    }
}

static gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data)
{
    (void)widget;
    PFApp *app = data;
    if (event->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK | GDK_SUPER_MASK))
        return FALSE;

    GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(app->window));
    if (focus && (GTK_IS_ENTRY(focus) || GTK_IS_SPIN_BUTTON(focus)))
        return FALSE;

    if (event->keyval == GDK_KEY_Escape) {
        if (app->active && app->active->sel_active) {
            pf_app_clear_selection(app);
            return TRUE;
        }
        return FALSE;
    }

    switch (event->keyval) {
    case GDK_KEY_b:
    case GDK_KEY_B:
        pf_app_set_tool(app, PF_TOOL_PENCIL);
        return TRUE;
    case GDK_KEY_e:
    case GDK_KEY_E:
        pf_app_set_tool(app, PF_TOOL_ERASER);
        return TRUE;
    case GDK_KEY_g:
    case GDK_KEY_G:
        pf_app_set_tool(app, PF_TOOL_FILL);
        return TRUE;
    case GDK_KEY_i:
    case GDK_KEY_I:
        pf_app_set_tool(app, PF_TOOL_PICKER);
        return TRUE;
    case GDK_KEY_s:
    case GDK_KEY_S:
        pf_app_set_tool(app, PF_TOOL_SELECT);
        return TRUE;
    case GDK_KEY_w:
    case GDK_KEY_W:
        pf_app_set_tool(app, PF_TOOL_WAND);
        return TRUE;
    case GDK_KEY_1:
    case GDK_KEY_2:
    case GDK_KEY_3:
    case GDK_KEY_4:
    case GDK_KEY_5:
    case GDK_KEY_6:
    case GDK_KEY_7:
    case GDK_KEY_8:
        app->brush_size = event->keyval - GDK_KEY_0;
        pf_ui_update_actions(app);
        {
            char *message = g_strdup_printf(pf_tr("Brush size: %d px"),
                                            app->brush_size);
            pf_ui_update_status(app, message);
            g_free(message);
        }
        return TRUE;
    case GDK_KEY_numbersign:
        pf_app_toggle_grid(app);
        return TRUE;
    default:
        return FALSE;
    }
}

/* ------------------------------------------------------------------ */
/* GAction callbacks                                                   */
/* ------------------------------------------------------------------ */

static void action_new(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_ui_new_dialog(data);
}

static void action_open(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_ui_open_dialog(data);
}

static void action_save(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_save_active(data, FALSE);
}

static void action_save_as(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_save_active(data, TRUE);
}

static void action_export(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_export_active(data);
}

static void action_undo(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    PFApp *app = data;
    if (app->active)
        pf_document_undo(app->active);
    pf_ui_update_actions(app);
}

static void action_redo(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    PFApp *app = data;
    if (app->active)
        pf_document_redo(app->active);
    pf_ui_update_actions(app);
}

static void action_zoom_in(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_zoom_step(data, +1);
}

static void action_zoom_out(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_zoom_step(data, -1);
}

static void action_settings(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_open_settings(data);
}

static void action_close_tab(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    PFApp *app = data;
    if (app->active)
        pf_app_close_document(app, app->active);
}

static void action_shortcuts(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_ui_info(data, pf_tr("Keyboard shortcuts"),
               pf_tr("B / E / G / I   pencil, eraser, fill, colour picker\n"
               "S / W           rectangular selection / magic wand\n"
               "1 .. 8          brush size\n"
               "#               toggle grid\n"
               "Ctrl+N          new canvas\n"
               "Ctrl+O          open a project or image\n"
               "Ctrl+S          save project\n"
               "Ctrl+Shift+S    save project as\n"
               "Ctrl+E          export PNG / JPEG / WebP\n"
               "Ctrl+Shift+X    crop to selection\n"
               "Ctrl+A          select all\n"
               "Ctrl+Shift+A    cancel selection\n"
               "Ctrl+BackSpace  fill selection\n"
               "Ctrl+Shift+N    generate noise\n"
               "Ctrl+Z          undo\n"
               "Ctrl+Shift+Z    redo\n"
               "Ctrl+plus/minus zoom in / out\n"
               "Ctrl+wheel      zoom over the canvas\n"
               "Ctrl+W          close tab\n"
               "Ctrl+,          settings window\n"
               "Ctrl+Q          quit\n\n"
               "Hotkeys can be changed in Settings -> Shortcuts."));
}

static void action_about(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    PFApp *app = data;
    const char *authors[] = {"PXelementa contributors", NULL};
    GtkWidget *dialog = gtk_about_dialog_new();
    gtk_about_dialog_set_program_name(GTK_ABOUT_DIALOG(dialog), "PXelementa");
    gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dialog), "3.1.0");
    gtk_about_dialog_set_comments(
        GTK_ABOUT_DIALOG(dialog),
        "A small pixel-art editor with grid canvases, limited colour books, "
        "TGA projects and PNG export. The editor is written in C with GTK 3; "
        "the separate settings window is written in C# with GtkSharp.");
    gtk_about_dialog_set_license_type(GTK_ABOUT_DIALOG(dialog), GTK_LICENSE_MIT_X11);
    gtk_about_dialog_set_authors(GTK_ABOUT_DIALOG(dialog), authors);
    gtk_about_dialog_set_logo_icon_name(GTK_ABOUT_DIALOG(dialog),
                                        "applications-graphics");
    gtk_window_set_transient_for(GTK_WINDOW(dialog), GTK_WINDOW(app->window));
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void action_quit(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    (void)action;
    (void)parameter;
    pf_app_quit(data);
}
