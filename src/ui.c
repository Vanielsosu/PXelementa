/*
 * PXelementa - main window construction and dialogs.
 */
#include "pf_ui.h"

#include <string.h>

#include "pf_app.h"
#include "pf_canvas.h"
#include "pf_config.h"
#include "pf_document.h"
#include "pf_export.h"
#include "pf_i18n.h"
#include "pf_noise.h"
#include "pf_palette.h"
#include "pf_symmetry.h"

#include <glib/gstdio.h>

static void on_tool_toggled(GtkToggleButton *button, gpointer data);
static void on_symmetry_toggled(GtkToggleButton *button, gpointer data);
static void on_welcome_custom(GtkButton *button, gpointer data);
static void on_palette_clicked(GtkWidget *widget, GdkEventButton *event, gpointer data);
static void on_color_changed(GtkColorButton *button, gpointer data);
static void on_brush_changed(GtkSpinButton *spin, gpointer data);
static void on_grid_toggled(GtkToggleButton *button, gpointer data);
static void on_palette_book_changed(GtkComboBox *combo, gpointer data);
static void on_switch_page(GtkNotebook *notebook, GtkWidget *page, guint page_num,
                           gpointer data);
static void on_tab_close_clicked(GtkButton *button, gpointer data);
static gboolean draw_palette(GtkWidget *widget, cairo_t *cr, gpointer data);
static gboolean draw_color(GtkWidget *widget, cairo_t *cr, gpointer data);
static void on_welcome_size(GtkButton *button, gpointer data);

#define SIDEBAR_WIDTH 262
#define PALETTE_COLS 6
#define PALETTE_CELL 26
#define PALETTE_GAP 4
#define PALETTE_PAD 6

static void add_class(GtkWidget *widget, const char *klass)
{
    gtk_style_context_add_class(gtk_widget_get_style_context(widget), klass);
}

static char *find_icon(const char *name)
{
    static char *icon_dir;
    if (!icon_dir) {
        const char *override = g_getenv("PXELEMENTA_ICONS");
        if (override && *override) {
            icon_dir = g_strdup(override);
        } else {
            char *exe = g_file_read_link("/proc/self/exe", NULL);
            if (exe) {
                char *dir = g_path_get_dirname(exe);
                char *candidate = g_build_filename(dir, "icons", NULL);
                if (g_file_test(candidate, G_FILE_TEST_IS_DIR)) {
                    icon_dir = g_strdup(candidate);
                } else {
                    char *up = g_build_filename(dir, "..", "icons", NULL);
                    if (g_file_test(up, G_FILE_TEST_IS_DIR))
                        icon_dir = g_strdup(up);
                    g_free(up);
                }
                g_free(candidate);
                g_free(dir);
                g_free(exe);
            }
            if (!icon_dir)
                icon_dir = g_strdup("icons");
        }
    }
    char *filename = g_strdup_printf("%s.png", name);
    char *path = g_build_filename(icon_dir, filename, NULL);
    g_free(filename);
    if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
        g_free(path);
        return NULL;
    }
    return path;
}

static GtkWidget *pf_icon_image(const char *name)
{
    char *path = find_icon(name);
    GtkWidget *image;
    if (path) {
        image = gtk_image_new_from_file(path);
        g_free(path);
    } else {
        image = gtk_image_new_from_icon_name("image-missing", GTK_ICON_SIZE_MENU);
    }
    gtk_image_set_pixel_size(GTK_IMAGE(image), 16);
    return image;
}

static void set_toolbar_label(GtkWidget *button, const char *text)
{
    if (!button)
        return;
    GtkWidget *box = gtk_bin_get_child(GTK_BIN(button));
    if (!box || !GTK_IS_BOX(box))
        return;
    GList *children = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = children; it; it = it->next) {
        if (GTK_IS_LABEL(it->data)) {
            gtk_label_set_text(GTK_LABEL(it->data), text);
            break;
        }
    }
    g_list_free(children);
}

static void apply_css(void)
{
    const char *css =
        "window { background-color: #17171c; color: #e6e6ec; }\n"
        "headerbar { background-image: none; background-color: #212128;"
        " border-bottom: 1px solid #0d0d11; box-shadow: none; min-height: 48px; }\n"
        "headerbar button { background-image: none; background-color: transparent;"
        " border: 1px solid transparent; box-shadow: none; text-shadow: none;"
        " color: #d5d5e0; padding: 4px 9px; }\n"
        "headerbar button:hover { background-color: #2f2f3a; border-color: #3c3c4a; }\n"
        "headerbar button:active { background-color: #3b3021; border-color: #6b5a32; }\n"
        ".pf-title { font-weight: bold; font-size: 15px; color: #f2d28a; }\n"
        ".pf-subtitle { font-size: 10px; color: #85858f; }\n"
        ".sidebar { background-color: #1d1d24; border-right: 1px solid #0d0d11;"
        " padding: 10px 12px 12px 12px; }\n"
        ".pf-section { font-size: 10px; font-weight: bold; color: #767684;"
        " letter-spacing: 1px; margin-top: 10px; margin-bottom: 3px; }\n"
        "button.pf-tool { background-image: none; background-color: #26262f;"
        " border: 1px solid #33333f; color: #cfcfda; box-shadow: none;"
        " text-shadow: none; padding: 6px 8px; border-radius: 4px; }\n"
        "button.pf-tool:hover { background-color: #30303b; }\n"
        "button.pf-tool:checked { background-color: #4b3c1f; border-color: #c69a3d;"
        " color: #ffdf9e; }\n"
        "button.pf-sym:checked { background-color: #163b45; border-color: #2ee0f5;"
        " color: #b8f6ff; }\n"
        ".pf-notebook { background-color: #17171c; }\n"
        "paned > separator { background-color: #0d0d11; min-width: 1px; }\n"
        "notebook header { background-color: #17171c; border: none; }\n"
        "notebook tab { background-color: #23232b; border: 1px solid #0d0d11;"
        " padding: 3px 6px 3px 10px; color: #a9a9b6; }\n"
        "notebook tab:checked { background-color: #2d2d38; color: #ffffff; }\n"
        "button.pf-tab-close { background-image: none; background-color: transparent;"
        " border: none; box-shadow: none; padding: 0 2px; min-width: 16px; min-height: 16px; }\n"
        "button.pf-tab-close:hover { background-color: #513333; border-radius: 3px; }\n"
        ".statusbar { background-color: #19191f; border-top: 1px solid #0d0d11;"
        " padding: 3px 10px; }\n"
        ".pf-status { color: #a8a8b6; font-size: 11px; }\n"
        ".pf-coords { color: #ffcd76; font-size: 11px; font-family: monospace; }\n"
        ".pf-zoom { color: #d8d8e2; font-size: 11px; font-family: monospace; }\n"
        "button.pf-zoom { background-image: none; background-color: #26262f;"
        " border: 1px solid #33333f; color: #d8d8e2; padding: 0 7px; min-height: 18px;"
        " box-shadow: none; }\n"
        "button.pf-zoom:hover { background-color: #32323e; }\n"
        ".pf-welcome-title { font-size: 34px; font-weight: bold; color: #f2d28a; }\n"
        ".pf-welcome-sub { font-size: 13px; color: #9a9aa8; }\n"
        ".pf-welcome-hint { font-size: 11px; color: #70707e; }\n"
        "button.pf-new-size { background-image: none; background-color: #26262f;"
        " border: 1px solid #3a3a48; color: #ececf2; padding: 10px 18px;"
        " border-radius: 5px; font-size: 14px; box-shadow: none; }\n"
        "button.pf-new-size:hover { background-color: #3b3021; border-color: #c69a3d;"
        " color: #ffdf9e; }\n"
        "checkbutton { color: #c9c9d4; }\n"
        "combobox button { background-image: none; background-color: #26262f;"
        " border: 1px solid #33333f; color: #d4d4de; box-shadow: none; }\n"
        "spinbutton { background-color: #26262f; color: #d4d4de; border: 1px solid #33333f; }\n"
        "colorbutton { border: 1px solid #3a3a48; }\n"
        "tooltip { background-color: #2b2b34; color: #e8e8ef; }\n";

    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;
    gtk_css_provider_load_from_data(provider, css, -1, &error);
    if (error) {
        g_warning("CSS parse error: %s", error->message);
        g_clear_error(&error);
    }
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

static GtkWidget *section_label(const char *text)
{
    GtkWidget *label = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
    add_class(label, "pf-section");
    return label;
}

static GtkWidget *toolbar_button(const char *icon_name, const char *label,
                                 const char *tooltip, const char *action)
{
    GtkWidget *button = gtk_button_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    if (icon_name) {
        GtkWidget *image = pf_icon_image(icon_name);
        gtk_box_pack_start(GTK_BOX(box), image, FALSE, FALSE, 0);
    }
    if (label) {
        GtkWidget *text = gtk_label_new(label);
        gtk_box_pack_start(GTK_BOX(box), text, FALSE, FALSE, 0);
    }
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(button), box);
    if (tooltip)
        gtk_widget_set_tooltip_text(button, tooltip);
    if (action)
        gtk_actionable_set_action_name(GTK_ACTIONABLE(button), action);
    return button;
}

static GtkWidget *icon_button(const char *icon_name, const char *tooltip,
                              const char *action)
{
    GtkWidget *button = gtk_button_new();
    gtk_button_set_image(GTK_BUTTON(button), pf_icon_image(icon_name));
    gtk_widget_set_tooltip_text(button, tooltip);
    if (action)
        gtk_actionable_set_action_name(GTK_ACTIONABLE(button), action);
    return button;
}

static GtkWidget *build_sidebar_header(PFApp *app)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    add_class(box, "sidebar");
    gtk_widget_set_size_request(box, SIDEBAR_WIDTH, -1);

    app->section_tools = section_label(pf_tr("TOOLS"));
    gtk_box_pack_start(GTK_BOX(box), app->section_tools, FALSE, FALSE, 0);
    GtkWidget *tool_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(tool_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(tool_grid), 4);
    const char *tool_names[] = {"Pencil", "Eraser", "Fill", "Picker", "Select",
                                "Wand"};
    const char *tool_tips[] = {
        "Pencil (B): draw with the primary colour",
        "Eraser (E): clear pixels to transparency",
        "Fill (G): flood fill an area",
        "Colour picker (I): pick a colour from the canvas",
        "Select (S): drag a rectangular selection; Ctrl+A selects all",
        "Smart select (W): select the connected area of the clicked colour"};
    const char *tool_icons[] = {"pencil", "eraser", "fill", "picker", "select",
                                "wand"};
    for (int i = 0; i < PF_TOOL_COUNT; i++) {
        GtkWidget *button = gtk_toggle_button_new();
        GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_widget_set_halign(inner, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(inner), pf_icon_image(tool_icons[i]),
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(inner), gtk_label_new(pf_tr(tool_names[i])),
                           FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(button), inner);
        gtk_widget_set_tooltip_text(button, pf_tr(tool_tips[i]));
        add_class(button, "pf-tool");
        gtk_widget_set_hexpand(button, TRUE);
        g_object_set_data(G_OBJECT(button), "pf-tool", GINT_TO_POINTER(i));
        g_signal_connect(button, "toggled", G_CALLBACK(on_tool_toggled), app);
        app->tool_buttons[i] = button;
        gtk_grid_attach(GTK_GRID(tool_grid), button, i % 2, i / 2, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(box), tool_grid, FALSE, FALSE, 0);

    app->section_symmetry = section_label(pf_tr("SYMMETRY"));
    gtk_box_pack_start(GTK_BOX(box), app->section_symmetry, FALSE, FALSE, 0);
    GtkWidget *sym_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *sym_h = gtk_toggle_button_new_with_label(pf_tr("Mirror H"));
    add_class(sym_h, "pf-tool");
    add_class(sym_h, "pf-sym");
    gtk_widget_set_hexpand(sym_h, TRUE);
    gtk_widget_set_tooltip_text(
        sym_h, pf_tr("Horizontal mirror symmetry (H) — combine with V for 4-way radial"));
    g_object_set_data(G_OBJECT(sym_h), "pf-sym-flag",
                      GUINT_TO_POINTER(PF_SYM_HORIZONTAL));
    g_signal_connect(sym_h, "toggled", G_CALLBACK(on_symmetry_toggled), app);
    app->sym_h_button = sym_h;

    GtkWidget *sym_v = gtk_toggle_button_new_with_label(pf_tr("Mirror V"));
    add_class(sym_v, "pf-tool");
    add_class(sym_v, "pf-sym");
    gtk_widget_set_hexpand(sym_v, TRUE);
    gtk_widget_set_tooltip_text(
        sym_v, pf_tr("Vertical mirror symmetry (V) — combine with H for 4-way radial"));
    g_object_set_data(G_OBJECT(sym_v), "pf-sym-flag",
                      GUINT_TO_POINTER(PF_SYM_VERTICAL));
    g_signal_connect(sym_v, "toggled", G_CALLBACK(on_symmetry_toggled), app);
    app->sym_v_button = sym_v;

    gtk_box_pack_start(GTK_BOX(sym_row), sym_h, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(sym_row), sym_v, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), sym_row, FALSE, FALSE, 0);

    GtkWidget *brush_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    app->label_brush = gtk_label_new(pf_tr("Brush size"));
    gtk_box_pack_start(GTK_BOX(brush_row), app->label_brush, FALSE, FALSE, 0);
    GtkWidget *spin = gtk_spin_button_new_with_range(1, 8, 1);
    gtk_widget_set_hexpand(spin, TRUE);
    gtk_widget_set_tooltip_text(spin, "Brush size in pixels (1-8)");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), app->brush_size);
    g_signal_connect(spin, "value-changed", G_CALLBACK(on_brush_changed), app);
    app->brush_spin = spin;
    gtk_box_pack_start(GTK_BOX(brush_row), spin, TRUE, TRUE, 0);
    gtk_widget_set_margin_top(brush_row, 8);
    gtk_box_pack_start(GTK_BOX(box), brush_row, FALSE, FALSE, 0);

    app->section_colour = section_label(pf_tr("COLOUR"));
    gtk_box_pack_start(GTK_BOX(box), app->section_colour, FALSE, FALSE, 0);
    GtkWidget *color_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    GtkWidget *swatch_frame = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(swatch_frame, 58, 58);
    GtkWidget *color_view = gtk_drawing_area_new();
    gtk_widget_set_size_request(color_view, 56, 56);
    g_signal_connect(color_view, "draw", G_CALLBACK(draw_color), app);
    gtk_container_add(GTK_CONTAINER(swatch_frame), color_view);
    app->color_view = color_view;
    gtk_box_pack_start(GTK_BOX(color_row), swatch_frame, FALSE, FALSE, 0);

    GtkWidget *color_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_valign(color_info, GTK_ALIGN_CENTER);
    GtkWidget *hex = gtk_label_new("#000000");
    gtk_label_set_xalign(GTK_LABEL(hex), 0.0f);
    add_class(hex, "pf-coords");
    app->color_hex_label = hex;
    gtk_box_pack_start(GTK_BOX(color_info), hex, FALSE, FALSE, 0);

    GtkWidget *color_button = gtk_color_button_new();
    gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(color_button), FALSE);
    gtk_widget_set_tooltip_text(color_button, "Choose a custom colour");
    gtk_widget_set_halign(color_button, GTK_ALIGN_START);
    g_signal_connect(color_button, "color-set", G_CALLBACK(on_color_changed), app);
    app->color_button = color_button;
    gtk_box_pack_start(GTK_BOX(color_info), color_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(color_row), color_info, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), color_row, FALSE, FALSE, 0);

    app->section_palette = section_label(pf_tr("PALETTE BOOK"));
    gtk_box_pack_start(GTK_BOX(box), app->section_palette, FALSE, FALSE, 0);
    GtkWidget *combo = gtk_combo_box_text_new();
    for (int i = 0; i < pf_palette_book_count(); i++) {
        const PFPaletteBook *book = pf_palette_book_at(i);
        char *label = g_strdup_printf("%s  (%d)", book->name, book->count);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), label);
        g_free(label);
    }
    gtk_widget_set_tooltip_text(combo, "Select a colour book (max 30 shades)");
    g_signal_connect(combo, "changed", G_CALLBACK(on_palette_book_changed), app);
    app->palette_combo = combo;
    gtk_box_pack_start(GTK_BOX(box), combo, FALSE, FALSE, 0);

    GtkWidget *palette_view = gtk_drawing_area_new();
    gtk_widget_set_tooltip_text(palette_view,
                                "Click a swatch to use it as the primary colour");
    g_signal_connect(palette_view, "draw", G_CALLBACK(draw_palette), app);
    gtk_widget_add_events(palette_view, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(palette_view, "button-press-event",
                     G_CALLBACK(on_palette_clicked), app);
    app->palette_view = palette_view;
    gtk_box_pack_start(GTK_BOX(box), palette_view, FALSE, FALSE, 0);

    app->section_shortcuts = section_label(pf_tr("SHORTCUTS"));
    gtk_box_pack_start(GTK_BOX(box), app->section_shortcuts, FALSE, FALSE, 0);
    GtkWidget *hint = gtk_label_new(pf_tr("B pencil  E eraser  G fill  I picker  S select  W wand\n"
                                          "H/V mirror  1..8 brush  # grid  Ctrl+wheel zoom\n"
                                          "Ctrl+A select all  Esc cancel  Ctrl+Shift+X crop\n"
                                          "Ctrl+BackSpace fill  Ctrl+Shift+N noise\n"
                                          "Ctrl+N new  Ctrl+S save  Ctrl+Z undo"));
    gtk_label_set_xalign(GTK_LABEL(hint), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(hint), TRUE);
    add_class(hint, "pf-welcome-hint");
    app->shortcut_label = hint;
    gtk_box_pack_start(GTK_BOX(box), hint, FALSE, FALSE, 0);

    return box;
}

static GtkWidget *build_statusbar(PFApp *app)
{
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    add_class(bar, "statusbar");

    GtkWidget *status = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(status), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(status), PANGO_ELLIPSIZE_END);
    gtk_widget_set_hexpand(status, TRUE);
    add_class(status, "pf-status");
    app->status_label = status;
    gtk_box_pack_start(GTK_BOX(bar), status, TRUE, TRUE, 0);

    GtkWidget *coords = gtk_label_new("x: --   y: --");
    gtk_widget_set_size_request(coords, 120, -1);
    add_class(coords, "pf-coords");
    app->coords_label = coords;
    gtk_box_pack_start(GTK_BOX(bar), coords, FALSE, FALSE, 0);

    GtkWidget *zoom_in = gtk_button_new_with_label("+");
    add_class(zoom_in, "pf-zoom");
    gtk_widget_set_tooltip_text(zoom_in, "Zoom in (Ctrl+plus)");
    gtk_actionable_set_action_name(GTK_ACTIONABLE(zoom_in), "app.zoom-in");
    app->zoom_in_button = zoom_in;
    gtk_box_pack_end(GTK_BOX(bar), zoom_in, FALSE, FALSE, 0);

    GtkWidget *zoom_label = gtk_label_new("800%");
    gtk_widget_set_size_request(zoom_label, 58, -1);
    gtk_label_set_xalign(GTK_LABEL(zoom_label), 0.5f);
    add_class(zoom_label, "pf-zoom");
    app->zoom_label = zoom_label;
    gtk_box_pack_end(GTK_BOX(bar), zoom_label, FALSE, FALSE, 0);

    GtkWidget *zoom_out = gtk_button_new_with_label("-");
    add_class(zoom_out, "pf-zoom");
    gtk_widget_set_tooltip_text(zoom_out, "Zoom out (Ctrl+minus)");
    gtk_actionable_set_action_name(GTK_ACTIONABLE(zoom_out), "app.zoom-out");
    app->zoom_out_button = zoom_out;
    gtk_box_pack_end(GTK_BOX(bar), zoom_out, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_check_button_new_with_label("Grid");
    gtk_widget_set_tooltip_text(grid, "Show pixel grid");
    g_signal_connect(grid, "toggled", G_CALLBACK(on_grid_toggled), app);
    app->grid_toggle = grid;
    gtk_box_pack_end(GTK_BOX(bar), grid, FALSE, FALSE, 0);

    return bar;
}

static void on_tool_toggled(GtkToggleButton *button, gpointer data)
{
    PFApp *app = data;
    if (!gtk_toggle_button_get_active(button))
        return;
    PFTool tool = (PFTool)GPOINTER_TO_INT(
        g_object_get_data(G_OBJECT(button), "pf-tool"));
    pf_app_set_tool(app, tool);
}

static void on_symmetry_toggled(GtkToggleButton *button, gpointer data)
{
    PFApp *app = data;
    unsigned int flag = (unsigned int)GPOINTER_TO_UINT(
        g_object_get_data(G_OBJECT(button), "pf-sym-flag"));
    bool active = gtk_toggle_button_get_active(button);
    bool current = (app->symmetry_mode & flag) != 0;
    if (active != current)
        pf_app_toggle_symmetry(app, flag);
}

static void on_brush_changed(GtkSpinButton *spin, gpointer data)
{
    PFApp *app = data;
    app->brush_size = gtk_spin_button_get_value_as_int(spin);
    char *msg = g_strdup_printf("Brush size: %d px", app->brush_size);
    pf_ui_update_status(app, msg);
    g_free(msg);
}

static void on_grid_toggled(GtkToggleButton *button, gpointer data)
{
    PFApp *app = data;
    bool show = gtk_toggle_button_get_active(button);
    if (show == app->show_grid)
        return;
    app->show_grid = show;
    for (int i = 0; i < gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook)); i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        PFDocument *doc = g_object_get_data(G_OBJECT(page), "pf-doc");
        if (doc)
            pf_canvas_refresh(PF_CANVAS(doc->canvas));
    }
    pf_ui_update_status(app, show ? "Grid on" : "Grid off");
}

static void on_palette_book_changed(GtkComboBox *combo, gpointer data)
{
    PFApp *app = data;
    int index = gtk_combo_box_get_active(combo);
    const PFPaletteBook *book = pf_palette_book_at(index);
    if (book)
        pf_app_set_palette_book(app, book->name);
}

static void on_color_changed(GtkColorButton *button, gpointer data)
{
    PFApp *app = data;
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(button), &rgba);
    PFColor color = pf_color_rgba((uint8_t)(rgba.red * 255.0 + 0.5),
                                  (uint8_t)(rgba.green * 255.0 + 0.5),
                                  (uint8_t)(rgba.blue * 255.0 + 0.5), 255);
    pf_app_select_color(app, color);
}

static void on_palette_clicked(GtkWidget *widget, GdkEventButton *event, gpointer data)
{
    (void)widget;
    PFApp *app = data;
    if (event->button != 1 && event->button != 3)
        return;
    const PFPaletteBook *book = pf_palette_book_find(app->config.palette_book);
    if (!book)
        book = pf_palette_book_at(0);
    if (!book)
        return;
    int stride = PALETTE_CELL + PALETTE_GAP;
    int col = (int)((event->x - PALETTE_PAD) / stride);
    int row = (int)((event->y - PALETTE_PAD) / stride);
    if (col < 0 || col >= PALETTE_COLS || row < 0)
        return;
    int cell_x = PALETTE_PAD + col * stride;
    int cell_y = PALETTE_PAD + row * stride;
    if (event->x < cell_x || event->x > cell_x + PALETTE_CELL ||
        event->y < cell_y || event->y > cell_y + PALETTE_CELL)
        return;
    int index = row * PALETTE_COLS + col;
    if (index < 0 || index >= book->count)
        return;
    if (event->button == 3) {
        app->secondary = book->colors[index];
        char hex[16];
        pf_color_to_hex(app->secondary, hex);
        char *msg = g_strdup_printf("Secondary colour %s", hex);
        pf_ui_update_status(app, msg);
        g_free(msg);
        return;
    }
    pf_app_select_color(app, book->colors[index]);
}

static void on_switch_page(GtkNotebook *notebook, GtkWidget *page, guint page_num,
                           gpointer data)
{
    (void)notebook;
    (void)page_num;
    PFApp *app = data;
    PFDocument *doc = g_object_get_data(G_OBJECT(page), "pf-doc");
    pf_app_set_active(app, doc);
}

static gboolean draw_palette(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    PFApp *app = data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    cairo_set_source_rgb(cr, 0.10, 0.10, 0.13);
    cairo_paint(cr);

    const PFPaletteBook *book = pf_palette_book_find(app->config.palette_book);
    if (!book)
        return TRUE;
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
    int stride = PALETTE_CELL + PALETTE_GAP;
    for (int i = 0; i < book->count; i++) {
        int col = i % PALETTE_COLS;
        int row = i / PALETTE_COLS;
        double x = PALETTE_PAD + col * stride;
        double y = PALETTE_PAD + row * stride;
        PFColor c = book->colors[i];
        cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0, 1.0);
        cairo_rectangle(cr, x, y, PALETTE_CELL, PALETTE_CELL);
        cairo_fill(cr);
        bool selected = pf_color_eq(c, app->primary);
        if (selected) {
            cairo_set_source_rgb(cr, 1.0, 0.85, 0.45);
            cairo_set_line_width(cr, 2);
            cairo_rectangle(cr, x + 1, y + 1, PALETTE_CELL - 2, PALETTE_CELL - 2);
        } else {
            cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
            cairo_set_line_width(cr, 1);
            cairo_rectangle(cr, x + 0.5, y + 0.5, PALETTE_CELL - 1, PALETTE_CELL - 1);
        }
        cairo_stroke(cr);
    }
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_DEFAULT);
    return TRUE;
}

static void paint_checker(GtkWidget *widget, cairo_t *cr)
{
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    const int tile = 7;
    for (int y = 0; y < alloc.height; y += tile) {
        for (int x = 0; x < alloc.width; x += tile) {
            bool light = (((x / tile) + (y / tile)) % 2) == 0;
            if (light)
                cairo_set_source_rgb(cr, 0.29, 0.29, 0.32);
            else
                cairo_set_source_rgb(cr, 0.16, 0.16, 0.18);
            cairo_rectangle(cr, x, y, tile, tile);
            cairo_fill(cr);
        }
    }
}

static gboolean draw_color(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    PFApp *app = data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    paint_checker(widget, cr);
    PFColor c = app->primary;
    if (c.a > 0) {
        cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0,
                              c.a / 255.0);
        cairo_rectangle(cr, 0, 0, alloc.width, alloc.height);
        cairo_fill(cr);
    }
    cairo_set_source_rgba(cr, 0, 0, 0, 0.8);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, 0.5, 0.5, alloc.width - 1, alloc.height - 1);
    cairo_stroke(cr);

    /* Secondary colour chip in the lower-right corner. */
    PFColor s = app->secondary;
    int chip = 16;
    cairo_set_source_rgba(cr, 0, 0, 0, 0.85);
    cairo_rectangle(cr, alloc.width - chip - 3, alloc.height - chip - 3, chip + 2,
                    chip + 2);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, s.r / 255.0, s.g / 255.0, s.b / 255.0, 1);
    cairo_rectangle(cr, alloc.width - chip - 2, alloc.height - chip - 2, chip, chip);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, alloc.width - chip - 1.5, alloc.height - chip - 1.5, chip + 1,
                    chip + 1);
    cairo_stroke(cr);
    return TRUE;
}

static GtkWidget *build_welcome_page(PFApp *app)
{
    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_halign(outer, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(outer, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(outer, TRUE);
    gtk_widget_set_vexpand(outer, TRUE);

    GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_halign(inner, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(inner, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new("PXelementa");
    add_class(title, "pf-welcome-title");
    gtk_box_pack_start(GTK_BOX(inner), title, FALSE, FALSE, 0);

    GtkWidget *sub = gtk_label_new(pf_tr("small canvases, limited palettes, honest pixels"));
    add_class(sub, "pf-welcome-sub");
    app->welcome_subtitle = sub;
    gtk_box_pack_start(GTK_BOX(inner), sub, FALSE, FALSE, 0);

    GtkWidget *prompt = gtk_label_new(pf_tr("Create a new canvas"));
    app->welcome_create = prompt;
    gtk_box_pack_start(GTK_BOX(inner), prompt, FALSE, FALSE, 6);

    GtkWidget *sizes = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_halign(sizes, GTK_ALIGN_CENTER);
    int values[] = {16, 32, 64};
    for (int i = 0; i < 3; i++) {
        char *label = g_strdup_printf("%d x %d", values[i], values[i]);
        GtkWidget *button = gtk_button_new_with_label(label);
        g_free(label);
        add_class(button, "pf-new-size");
        g_object_set_data(G_OBJECT(button), "pf-size",
                          GINT_TO_POINTER(values[i]));
        g_signal_connect(button, "clicked", G_CALLBACK(on_welcome_size), app);
        gtk_box_pack_start(GTK_BOX(sizes), button, FALSE, FALSE, 0);
    }
    GtkWidget *custom_btn = gtk_button_new_with_label(pf_tr("Custom..."));
    add_class(custom_btn, "pf-new-size");
    g_signal_connect(custom_btn, "clicked", G_CALLBACK(on_welcome_custom), app);
    app->welcome_custom = custom_btn;
    gtk_box_pack_start(GTK_BOX(sizes), custom_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(inner), sizes, FALSE, FALSE, 0);

    GtkWidget *or = gtk_label_new(pf_tr("or drop a TGA, PNG, JPEG or WebP file here"));
    add_class(or, "pf-welcome-hint");
    app->welcome_or = or;
    gtk_box_pack_start(GTK_BOX(inner), or, FALSE, FALSE, 12);

    GtkWidget *open = toolbar_button("open", pf_tr("Open project..."),
                                     pf_tr("Open a .tga project"), "app.open");
    app->welcome_open = open;
    gtk_widget_set_halign(open, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(inner), open, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(outer), inner, FALSE, FALSE, 0);
    return outer;
}

static void on_welcome_size(GtkButton *button, gpointer data)
{
    PFApp *app = data;
    int size = GPOINTER_TO_INT(
        g_object_get_data(G_OBJECT(button), "pf-size"));
    pf_app_new_document(app, size, size);
}

static void on_welcome_custom(GtkButton *button, gpointer data)
{
    (void)button;
    pf_ui_new_dialog(data);
}

static void apply_menu(PFApp *app)
{
    if (!app->menu_button)
        return;
    GMenu *menu = g_menu_new();
    GMenu *edit = g_menu_new();
    g_menu_append(edit, pf_tr("Select all (Ctrl+A)"), "app.select-all");
    g_menu_append(edit, pf_tr("Cancel selection (Esc)"), "app.select-none");
    g_menu_append(edit, pf_tr("Fill selection (Ctrl+BackSpace)"), "app.fill-selection");
    g_menu_append(edit, pf_tr("Fill selection by colour..."),
                  "app.fill-selection-color");
    g_menu_append(edit, pf_tr("Crop to selection (Ctrl+Shift+X)"), "app.crop");
    g_menu_append(edit, pf_tr("Generate noise..."), "app.noise");
    g_menu_append_section(menu, NULL, G_MENU_MODEL(edit));
    g_object_unref(edit);
    g_menu_append(menu, pf_tr("Keyboard shortcuts"), "app.shortcuts");
    g_menu_append(menu, pf_tr("About PXelementa"), "app.about");
    g_menu_append(menu, pf_tr("Quit"), "app.quit");
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(app->menu_button), G_MENU_MODEL(menu));
    g_object_unref(menu);
}

void pf_ui_build(PFApp *app)
{
    apply_css();

    GtkSettings *settings = gtk_settings_get_default();
    g_object_set(settings, "gtk-application-prefer-dark-theme", TRUE, NULL);

    app->window = gtk_application_window_new(app->application);
    gtk_window_set_title(GTK_WINDOW(app->window), "PXelementa - Pixel Art Editor");
    gtk_window_set_default_size(GTK_WINDOW(app->window), app->config.window_width,
                                app->config.window_height);
    const char *app_icon_names[] = {"pxelementa-app-256", "pxelementa-app-512",
                                    "pxelementa-app", "app"};
    for (size_t i = 0; i < G_N_ELEMENTS(app_icon_names); i++) {
        char *app_icon = find_icon(app_icon_names[i]);
        if (!app_icon)
            continue;
        gtk_window_set_icon_from_file(GTK_WINDOW(app->window), app_icon, NULL);
        g_free(app_icon);
        break;
    }
    gtk_widget_set_size_request(app->window, 920, 600);

    /* Header bar: brand + document subtitle. */
    GtkWidget *header = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header), TRUE);
    GtkWidget *title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *title = gtk_label_new("PXelementa");
    add_class(title, "pf-title");
    GtkWidget *subtitle = gtk_label_new("no project open");
    add_class(subtitle, "pf-subtitle");
    gtk_label_set_ellipsize(GTK_LABEL(subtitle), PANGO_ELLIPSIZE_MIDDLE);
    gtk_widget_set_size_request(subtitle, 240, -1);
    app->subtitle_label = subtitle;
    gtk_box_pack_start(GTK_BOX(title_box), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(title_box), subtitle, FALSE, FALSE, 0);
    gtk_header_bar_set_custom_title(GTK_HEADER_BAR(header), title_box);
    app->header_bar = header;

    GtkWidget *new_button = toolbar_button("new", pf_tr("New"),
                                           pf_tr("New canvas (Ctrl+N)"), "app.new");
    GtkWidget *open_button = toolbar_button("open", pf_tr("Open"),
                                            pf_tr("Open a .tga project (Ctrl+O)"),
                                            "app.open");
    GtkWidget *save_button = toolbar_button("save", pf_tr("Save"),
                                            pf_tr("Save project (Ctrl+S)"), "app.save");
    app->save_button = save_button;
    app->label_new = new_button;
    app->label_open = open_button;
    app->label_save = save_button;
    GtkWidget *undo_button = icon_button("undo", pf_tr("Undo (Ctrl+Z)"), "app.undo");
    GtkWidget *redo_button = icon_button("redo", pf_tr("Redo (Ctrl+Shift+Z)"),
                                         "app.redo");
    app->undo_button = undo_button;
    app->redo_button = redo_button;
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), new_button);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), open_button);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), save_button);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), gtk_separator_new(GTK_ORIENTATION_VERTICAL));
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), undo_button);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), redo_button);

    GtkWidget *export_button = toolbar_button("export", pf_tr("Export..."),
                                              pf_tr("Export image as PNG, JPEG or WebP (Ctrl+E)"),
                                              "app.export");
    GtkWidget *settings_button = toolbar_button("settings", pf_tr("Settings"),
                                                pf_tr("Open the settings window (Ctrl+,)"),
                                                "app.settings");
    app->export_button = export_button;
    app->settings_button = settings_button;
    app->label_export = export_button;
    app->label_settings = settings_button;
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), settings_button);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), export_button);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), gtk_separator_new(GTK_ORIENTATION_VERTICAL));

    GtkWidget *menu_button = gtk_menu_button_new();
    gtk_button_set_image(GTK_BUTTON(menu_button), pf_icon_image("menu"));
    gtk_widget_set_tooltip_text(menu_button, pf_tr("More actions"));
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), menu_button);
    apply_menu(app);
    gtk_window_set_titlebar(GTK_WINDOW(app->window), header);

    /* Body: sidebar + notebook. */
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *body = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    GtkWidget *sidebar = build_sidebar_header(app);
    gtk_paned_pack1(GTK_PANED(body), sidebar, FALSE, FALSE);
    gtk_paned_set_position(GTK_PANED(body), SIDEBAR_WIDTH);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(notebook), TRUE);
    gtk_notebook_set_tab_pos(GTK_NOTEBOOK(notebook), GTK_POS_TOP);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(notebook), FALSE);
    g_signal_connect(notebook, "switch-page", G_CALLBACK(on_switch_page), app);
    add_class(notebook, "pf-notebook");
    app->notebook = notebook;
    gtk_widget_set_hexpand(notebook, TRUE);
    gtk_paned_pack2(GTK_PANED(body), notebook, TRUE, FALSE);

    gtk_box_pack_start(GTK_BOX(root), body, TRUE, TRUE, 0);
    GtkWidget *statusbar = build_statusbar(app);
    gtk_box_pack_end(GTK_BOX(root), statusbar, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(app->window), root);

    pf_ui_refresh_palette(app);
    pf_ui_refresh_color(app);
    pf_ui_update_actions(app);
    pf_ui_update_zoom(app);
    pf_ui_show_welcome(app);
    gtk_widget_show_all(app->window);
}

void pf_ui_show_welcome(PFApp *app)
{
    if (app->welcome_page)
        return;
    GtkWidget *page = build_welcome_page(app);
    app->welcome_page = page;
    gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), page, NULL);
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(app->notebook), FALSE);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook),
                                  gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook)) - 1);
    gtk_widget_show_all(page);
    pf_ui_update_actions(app);
}

void pf_ui_remove_welcome(PFApp *app)
{
    if (!app->welcome_page)
        return;
    int page = gtk_notebook_page_num(GTK_NOTEBOOK(app->notebook), app->welcome_page);
    if (page >= 0)
        gtk_notebook_remove_page(GTK_NOTEBOOK(app->notebook), page);
    app->welcome_page = NULL;
}

void pf_ui_attach_document(PFApp *app, PFDocument *doc)
{
    pf_ui_remove_welcome(app);
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(app->notebook), TRUE);

    GtkWidget *tab_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *label = gtk_label_new(doc->title);
    gtk_widget_set_tooltip_text(label,
                                doc->path ? doc->path : "Unsaved project");
    gtk_box_pack_start(GTK_BOX(tab_box), label, FALSE, FALSE, 0);
    GtkWidget *close = gtk_button_new();
    add_class(close, "pf-tab-close");
    gtk_button_set_relief(GTK_BUTTON(close), GTK_RELIEF_NONE);
    gtk_button_set_focus_on_click(GTK_BUTTON(close), FALSE);
    gtk_button_set_image(GTK_BUTTON(close), pf_icon_image("close"));
    gtk_widget_set_tooltip_text(close, "Close tab");
    g_object_set_data(G_OBJECT(close), "pf-doc", doc);
    g_signal_connect(close, "clicked", G_CALLBACK(on_tab_close_clicked), app);
    gtk_box_pack_start(GTK_BOX(tab_box), close, FALSE, FALSE, 0);
    gtk_widget_show_all(tab_box);

    doc->tab_label = tab_box;
    doc->tab_title = label;
    doc->close_button = close;
    int page = gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), doc->page, tab_box);
    gtk_container_child_set(GTK_CONTAINER(app->notebook), doc->page,
                            "tab-expand", FALSE, NULL);
    gtk_widget_show_all(doc->page);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), page);
    pf_document_refresh_title(doc);
    pf_ui_update_actions(app);
    pf_ui_update_status(app, NULL);
}

static void on_tab_close_clicked(GtkButton *button, gpointer data)
{
    PFApp *app = data;
    PFDocument *doc = g_object_get_data(G_OBJECT(button), "pf-doc");
    if (doc)
        pf_app_close_document(app, doc);
}

void pf_ui_update_tab(PFDocument *doc)
{
    if (!doc)
        return;
    char *label = g_strdup_printf("%s%s", doc->title, doc->dirty ? " •" : "");
    if (doc->tab_title)
        gtk_label_set_text(GTK_LABEL(doc->tab_title), label);
    g_free(label);
    if (doc->app && doc->app->active == doc)
        pf_ui_update_status(doc->app, NULL);
}

void pf_ui_update_actions(PFApp *app)
{
    if (!app || !app->window)
        return;
    bool has_doc = app->active != NULL;
    gtk_widget_set_sensitive(app->save_button, has_doc);
    gtk_widget_set_sensitive(app->export_button, has_doc);
    gtk_widget_set_sensitive(app->undo_button,
                             has_doc && app->active->undo_count > 0);
    gtk_widget_set_sensitive(app->redo_button,
                             has_doc && app->active->redo_count > 0);
    gtk_widget_set_sensitive(app->settings_button, TRUE);

    for (int i = 0; i < PF_TOOL_COUNT; i++) {
        GtkWidget *button = app->tool_buttons[i];
        if (!button)
            continue;
        g_signal_handlers_block_by_func(button, on_tool_toggled, app);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button),
                                     (PFTool)i == app->tool);
        g_signal_handlers_unblock_by_func(button, on_tool_toggled, app);
    }
    if (app->sym_h_button) {
        g_signal_handlers_block_by_func(app->sym_h_button,
                                        on_symmetry_toggled, app);
        gtk_toggle_button_set_active(
            GTK_TOGGLE_BUTTON(app->sym_h_button),
            (app->symmetry_mode & PF_SYM_HORIZONTAL) != 0);
        g_signal_handlers_unblock_by_func(app->sym_h_button,
                                          on_symmetry_toggled, app);
    }
    if (app->sym_v_button) {
        g_signal_handlers_block_by_func(app->sym_v_button,
                                        on_symmetry_toggled, app);
        gtk_toggle_button_set_active(
            GTK_TOGGLE_BUTTON(app->sym_v_button),
            (app->symmetry_mode & PF_SYM_VERTICAL) != 0);
        g_signal_handlers_unblock_by_func(app->sym_v_button,
                                          on_symmetry_toggled, app);
    }
    if (app->brush_spin && !gtk_widget_has_focus(app->brush_spin))
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->brush_spin),
                                  app->brush_size);
    if (app->grid_toggle) {
        g_signal_handlers_block_by_func(app->grid_toggle, on_grid_toggled, app);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->grid_toggle),
                                     app->show_grid);
        g_signal_handlers_unblock_by_func(app->grid_toggle, on_grid_toggled, app);
    }
    pf_ui_update_zoom(app);
}

void pf_ui_update_zoom(PFApp *app)
{
    if (!app)
        return;
    int percent = app->zoom * 100;
    char *text = g_strdup_printf("%d%%", percent);
    if (app->zoom_label)
        gtk_label_set_text(GTK_LABEL(app->zoom_label), text);
    g_free(text);
    if (app->zoom_out_button)
        gtk_widget_set_sensitive(app->zoom_out_button, app->zoom > 1);
    if (app->zoom_in_button)
        gtk_widget_set_sensitive(app->zoom_in_button, app->zoom < 32);
    if (!app->notebook)
        return;
    int pages = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    for (int i = 0; i < pages; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        PFDocument *doc = g_object_get_data(G_OBJECT(page), "pf-doc");
        if (doc && doc->canvas)
            pf_canvas_update_layout(PF_CANVAS(doc->canvas));
    }
}

void pf_ui_update_status(PFApp *app, const char *text)
{
    if (!app || !app->status_label)
        return;
    char *buffer;
    if (text) {
        buffer = g_strdup(text);
    } else if (app->active && app->active->image) {
        buffer = g_strdup_printf(pf_tr("Editing %s — %d x %d px%s%s"), app->active->title,
                                 app->active->image->w, app->active->image->h,
                                 app->active->dirty ? pf_tr(" — unsaved changes") : "",
                                 app->active->path ? "" : pf_tr(" — not saved yet"));
    } else {
        buffer = g_strdup(pf_tr("Ready. Create a canvas with Ctrl+N or open a .tga file."));
    }
    gtk_label_set_text(GTK_LABEL(app->status_label), buffer);
    g_free(buffer);

    if (app->subtitle_label) {
        if (app->active && app->active->image) {
            char *sub = g_strdup_printf(
                "%d x %d px  ·  %s%s", app->active->image->w,
                app->active->image->h,
                app->active->path ? app->active->path : "unsaved project",
                app->active->dirty ? "  •" : "");
            gtk_label_set_text(GTK_LABEL(app->subtitle_label), sub);
            g_free(sub);
        } else {
            gtk_label_set_text(GTK_LABEL(app->subtitle_label), pf_tr("no project open"));
        }
    }
}

void pf_ui_update_cursor(PFApp *app, int x, int y, bool valid)
{
    if (!app || !app->coords_label)
        return;
    char *text;
    if (valid)
        text = g_strdup_printf("x: %2d   y: %2d", x, y);
    else
        text = g_strdup("x: --   y: --");
    gtk_label_set_text(GTK_LABEL(app->coords_label), text);
    g_free(text);
}

void pf_ui_refresh_palette(PFApp *app)
{
    if (!app || !app->palette_view)
        return;
    const PFPaletteBook *book = pf_palette_book_find(app->config.palette_book);
    if (!book) {
        book = pf_palette_book_at(0);
        if (book) {
            g_strlcpy(app->config.palette_book, book->name,
                      sizeof(app->config.palette_book));
        }
    }
    if (app->palette_combo) {
        int index = 0;
        g_signal_handlers_block_by_func(app->palette_combo,
                                        on_palette_book_changed, app);
        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->palette_combo));
        for (int i = 0; i < pf_palette_book_count(); i++) {
            const PFPaletteBook *candidate = pf_palette_book_at(i);
            char *text = g_strdup_printf("%s  (%d)", candidate->name,
                                         candidate->count);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->palette_combo),
                                           text);
            g_free(text);
            if (book && candidate && g_strcmp0(candidate->name, book->name) == 0)
                index = i;
        }
        gtk_combo_box_set_active(GTK_COMBO_BOX(app->palette_combo), index);
        g_signal_handlers_unblock_by_func(app->palette_combo,
                                          on_palette_book_changed, app);
    }
    if (!book)
        return;
    int rows = (book->count + PALETTE_COLS - 1) / PALETTE_COLS;
    int width = PALETTE_PAD * 2 + PALETTE_COLS * PALETTE_CELL +
                (PALETTE_COLS - 1) * PALETTE_GAP;
    int height = PALETTE_PAD * 2 + rows * PALETTE_CELL + (rows - 1) * PALETTE_GAP;
    gtk_widget_set_size_request(app->palette_view, width, height);
    gtk_widget_queue_draw(app->palette_view);
}

void pf_ui_refresh_color(PFApp *app)
{
    if (!app)
        return;
    char hex[16];
    pf_color_to_hex(app->primary, hex);
    if (app->color_hex_label) {
        char *text = g_strdup_printf("%s", hex);
        gtk_label_set_text(GTK_LABEL(app->color_hex_label), text);
        g_free(text);
    }
    if (app->color_view)
        gtk_widget_queue_draw(app->color_view);
    if (app->palette_view)
        gtk_widget_queue_draw(app->palette_view);
    if (app->color_button) {
        GdkRGBA rgba = {app->primary.r / 255.0, app->primary.g / 255.0,
                        app->primary.b / 255.0, 1.0};
        g_signal_handlers_block_by_func(app->color_button, on_color_changed, app);
        gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(app->color_button), &rgba);
        g_signal_handlers_unblock_by_func(app->color_button, on_color_changed, app);
    }
}

void pf_ui_retranslate(PFApp *app)
{
    if (!app || !app->window)
        return;
    /* Header toolbar */
    const char *toolbar_keys[][2] = {
        {"New", "New canvas (Ctrl+N)"},
        {"Open", "Open a .tga project (Ctrl+O)"},
        {"Save", "Save project (Ctrl+S)"},
        {"Export...", "Export image as PNG, JPEG or WebP (Ctrl+E)"},
        {"Settings", "Open the settings window (Ctrl+,)"},
    };
    GtkWidget *toolbar_widgets[] = {app->label_new, app->label_open, app->label_save,
                                    app->label_export, app->label_settings};
    for (int i = 0; i < 5; i++) {
        set_toolbar_label(toolbar_widgets[i], pf_tr(toolbar_keys[i][0]));
        if (toolbar_widgets[i])
            gtk_widget_set_tooltip_text(toolbar_widgets[i], pf_tr(toolbar_keys[i][1]));
    }
    if (app->undo_button)
        gtk_widget_set_tooltip_text(app->undo_button, pf_tr("Undo (Ctrl+Z)"));
    if (app->redo_button)
        gtk_widget_set_tooltip_text(app->redo_button, pf_tr("Redo (Ctrl+Shift+Z)"));
    if (app->menu_button)
        gtk_widget_set_tooltip_text(app->menu_button, pf_tr("More actions"));

    /* Sidebar */
    const char *tool_names[] = {"Pencil", "Eraser", "Fill", "Picker", "Select",
                                "Wand"};
    const char *tool_tips[] = {
        "Pencil (B): draw with the primary colour",
        "Eraser (E): clear pixels to transparency",
        "Fill (G): flood fill an area",
        "Colour picker (I): pick a colour from the canvas",
        "Select (S): drag a rectangular selection; Ctrl+A selects all",
        "Smart select (W): select the connected area of the clicked colour"};
    for (int i = 0; i < PF_TOOL_COUNT; i++) {
        if (app->tool_buttons[i]) {
            set_toolbar_label(app->tool_buttons[i], pf_tr(tool_names[i]));
            gtk_widget_set_tooltip_text(app->tool_buttons[i], pf_tr(tool_tips[i]));
        }
    }
    if (app->section_tools)
        gtk_label_set_text(GTK_LABEL(app->section_tools), pf_tr("TOOLS"));
    if (app->section_symmetry)
        gtk_label_set_text(GTK_LABEL(app->section_symmetry), pf_tr("SYMMETRY"));
    if (app->sym_h_button)
        gtk_button_set_label(GTK_BUTTON(app->sym_h_button), pf_tr("Mirror H"));
    if (app->sym_v_button)
        gtk_button_set_label(GTK_BUTTON(app->sym_v_button), pf_tr("Mirror V"));
    if (app->section_colour)
        gtk_label_set_text(GTK_LABEL(app->section_colour), pf_tr("COLOUR"));
    if (app->section_palette)
        gtk_label_set_text(GTK_LABEL(app->section_palette), pf_tr("PALETTE BOOK"));
    if (app->section_shortcuts)
        gtk_label_set_text(GTK_LABEL(app->section_shortcuts), pf_tr("SHORTCUTS"));
    if (app->label_brush)
        gtk_label_set_text(GTK_LABEL(app->label_brush), pf_tr("Brush size"));
    if (app->shortcut_label)
        gtk_label_set_text(GTK_LABEL(app->shortcut_label),
                           pf_tr("B pencil  E eraser  G fill  I picker  S select  W wand\n"
                                 "H/V mirror  1..8 brush  # grid  Ctrl+wheel zoom\n"
                                 "Ctrl+A select all  Esc cancel  Ctrl+Shift+X crop\n"
                                 "Ctrl+BackSpace fill  Ctrl+Shift+N noise\n"
                                 "Ctrl+N new  Ctrl+S save  Ctrl+Z undo"));
    if (app->brush_spin)
        gtk_widget_set_tooltip_text(app->brush_spin, pf_tr("Brush size in pixels (1-8)"));
    if (app->palette_combo)
        gtk_widget_set_tooltip_text(app->palette_combo,
                                    pf_tr("Select a colour book (max 30 shades)"));
    if (app->palette_view)
        gtk_widget_set_tooltip_text(app->palette_view,
                                    pf_tr("Click a swatch to use it as the primary colour"));
    if (app->color_button)
        gtk_widget_set_tooltip_text(app->color_button, pf_tr("Choose a custom colour"));
    if (app->grid_toggle)
        gtk_widget_set_tooltip_text(app->grid_toggle, pf_tr("Show pixel grid"));

    /* Welcome page */
    if (app->welcome_subtitle)
        gtk_label_set_text(GTK_LABEL(app->welcome_subtitle),
                           pf_tr("small canvases, limited palettes, honest pixels"));
    if (app->welcome_create)
        gtk_label_set_text(GTK_LABEL(app->welcome_create), pf_tr("Create a new canvas"));
    if (app->welcome_custom)
        gtk_button_set_label(GTK_BUTTON(app->welcome_custom), pf_tr("Custom..."));
    if (app->welcome_or)
        gtk_label_set_text(GTK_LABEL(app->welcome_or),
                           pf_tr("or drop a TGA, PNG, JPEG or WebP file here"));
    if (app->welcome_open) {
        set_toolbar_label(app->welcome_open, pf_tr("Open project..."));
        gtk_widget_set_tooltip_text(app->welcome_open, pf_tr("Open a .tga project"));
    }
    apply_menu(app);
    pf_ui_update_status(app, NULL);
}

/* ------------------------------------------------------------------ */
/* Dialogs                                                             */
/* ------------------------------------------------------------------ */

void pf_ui_error(PFApp *app, const char *title, const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", title);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s",
                                             message ? message : "Unknown error");
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void pf_ui_info(PFApp *app, const char *title, const char *message)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO, GTK_BUTTONS_CLOSE, "%s", title);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s",
                                             message ? message : "");
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

typedef struct {
    GtkWidget *width_spin;
    GtkWidget *height_spin;
} NewCanvasWidgets;

static void on_new_preset_clicked(GtkButton *button, gpointer data)
{
    NewCanvasWidgets *w = data;
    int pw = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "pf-preset-w"));
    int ph = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "pf-preset-h"));
    if (pw >= PF_MIN_CANVAS && ph >= PF_MIN_CANVAS) {
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(w->width_spin), pw);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(w->height_spin), ph);
    }
}

void pf_ui_new_dialog(PFApp *app)
{
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        pf_tr("New Canvas"), GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, pf_tr("Cancel"),
        GTK_RESPONSE_CANCEL, pf_tr("Create"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);

    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);
    gtk_widget_set_margin_top(box, 14);
    gtk_widget_set_margin_bottom(box, 14);
    gtk_box_pack_start(
        GTK_BOX(box),
        gtk_label_new(pf_tr("Choose a preset or enter custom canvas dimensions (1-4096 px):")),
        FALSE, FALSE, 0);

    int initial = app->config.default_grid;
    if (!pf_image_size_ok(initial, initial))
        initial = 32;

    GtkWidget *dim_grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(dim_grid), 10);
    gtk_grid_set_row_spacing(GTK_GRID(dim_grid), 8);

    GtkWidget *w_label = gtk_label_new(pf_tr("Width (px)"));
    gtk_label_set_xalign(GTK_LABEL(w_label), 0.0f);
    GtkWidget *w_spin = gtk_spin_button_new_with_range(PF_MIN_CANVAS, PF_MAX_CANVAS, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w_spin), initial);
    gtk_widget_set_hexpand(w_spin, TRUE);

    GtkWidget *h_label = gtk_label_new(pf_tr("Height (px)"));
    gtk_label_set_xalign(GTK_LABEL(h_label), 0.0f);
    GtkWidget *h_spin = gtk_spin_button_new_with_range(PF_MIN_CANVAS, PF_MAX_CANVAS, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(h_spin), initial);
    gtk_widget_set_hexpand(h_spin, TRUE);

    gtk_grid_attach(GTK_GRID(dim_grid), w_label, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(dim_grid), w_spin, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(dim_grid), h_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(dim_grid), h_spin, 1, 1, 1, 1);
    gtk_box_pack_start(GTK_BOX(box), dim_grid, FALSE, FALSE, 0);

    NewCanvasWidgets widgets = {w_spin, h_spin};
    static const int presets[6][2] = {
        {16, 16}, {32, 32}, {64, 64},
        {128, 96}, {128, 128}, {256, 256},
    };
    GtkWidget *preset_grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(preset_grid), 6);
    gtk_grid_set_row_spacing(GTK_GRID(preset_grid), 6);
    for (int i = 0; i < 6; i++) {
        char *label = g_strdup_printf("%d x %d", presets[i][0], presets[i][1]);
        GtkWidget *btn = gtk_button_new_with_label(label);
        g_free(label);
        gtk_widget_set_hexpand(btn, TRUE);
        g_object_set_data(G_OBJECT(btn), "pf-preset-w",
                          GINT_TO_POINTER(presets[i][0]));
        g_object_set_data(G_OBJECT(btn), "pf-preset-h",
                          GINT_TO_POINTER(presets[i][1]));
        g_signal_connect(btn, "clicked", G_CALLBACK(on_new_preset_clicked), &widgets);
        gtk_grid_attach(GTK_GRID(preset_grid), btn, i % 3, i / 3, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(box), preset_grid, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(area), box, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    GtkWidget *create_btn = gtk_dialog_get_widget_for_response(
        GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);
    if (create_btn)
        gtk_widget_grab_focus(create_btn);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int w = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w_spin));
        int h = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(h_spin));
        gtk_widget_destroy(dialog);
        pf_app_new_document(app, w, h);
    } else {
        gtk_widget_destroy(dialog);
    }
}

typedef struct {
    GtkWidget *nearest_row;
    GtkWidget *nearest_spin;
    GtkWidget *cell_row;
    GtkWidget *cell_spin;
    GtkWidget *algorithm_combo;
} NoiseDialogWidgets;

static void on_noise_mode_changed(GtkComboBox *combo, gpointer data)
{
    NoiseDialogWidgets *widgets = data;
    int mode = gtk_combo_box_get_active(combo);
    gtk_widget_set_sensitive(widgets->nearest_row, mode == PF_NOISE_NEAREST);
    gtk_widget_set_sensitive(widgets->nearest_spin, mode == PF_NOISE_NEAREST);
    (void)widgets->cell_row;
    (void)widgets->cell_spin;
}

static void on_noise_algorithm_changed(GtkComboBox *combo, gpointer data)
{
    NoiseDialogWidgets *widgets = data;
    int algorithm = gtk_combo_box_get_active(combo);
    bool needs_cell = algorithm != PF_NOISE_UNIFORM;
    gtk_widget_set_sensitive(widgets->cell_row, needs_cell);
    gtk_widget_set_sensitive(widgets->cell_spin, needs_cell);
}

static gboolean draw_fill_swatch(GtkWidget *widget, cairo_t *cr,
                                  gpointer data) {
    (void)widget;
    const PFColor *color = data;
    double r = color->r / 255.0;
    double g = color->g / 255.0;
    double b = color->b / 255.0;
    cairo_set_source_rgb(cr, r, g, b);
    cairo_paint(cr);
    cairo_set_source_rgba(cr, 0.05, 0.05, 0.07, 0.85);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, 24.0, 24.0);
    cairo_stroke(cr);
    return TRUE;
}

static void on_fill_choice_clicked(GtkButton *button, gpointer data)
{
    PFApp *app = data;
    const PFColor *color = g_object_get_data(G_OBJECT(button), "pf-color");
    GtkWidget *dialog = g_object_get_data(G_OBJECT(button), "pf-dialog");
    if (color)
        pf_app_fill_selection_with_color(app, *color);
    if (dialog)
        gtk_widget_destroy(dialog);
}

void pf_ui_fill_selection_dialog(PFApp *app)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image)
        return;
    if (!doc->sel_active) {
        pf_ui_update_status(app, pf_tr("Select an area first (S or Ctrl+A)"));
        return;
    }
    const PFPaletteBook *book = pf_palette_book_find(app->config.palette_book);
    if (!book)
        book = pf_palette_book_at(0);
    if (!book)
        return;

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        pf_tr("Fill selection with colour"), GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, pf_tr("Cancel"),
        GTK_RESPONSE_CANCEL, NULL);
    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(box, 18);
    gtk_widget_set_margin_end(box, 18);
    gtk_widget_set_margin_top(box, 14);
    gtk_widget_set_margin_bottom(box, 14);
    gtk_box_pack_start(GTK_BOX(box),
                       gtk_label_new(pf_tr("Choose a colour for the selection:")),
                       FALSE, FALSE, 0);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 4);
    for (int i = 0; i < book->count; i++) {
        GtkWidget *button = gtk_button_new();
        GtkWidget *swatch = gtk_drawing_area_new();
        gtk_widget_set_size_request(swatch, 26, 26);
        g_signal_connect(swatch, "draw", G_CALLBACK(draw_fill_swatch),
                         (gpointer)&book->colors[i]);
        gtk_container_add(GTK_CONTAINER(button), swatch);
        g_object_set_data(G_OBJECT(button), "pf-color",
                          (gpointer)(uintptr_t)&book->colors[i]);
        g_object_set_data(G_OBJECT(button), "pf-dialog", dialog);
        g_signal_connect(button, "clicked",
                         G_CALLBACK(on_fill_choice_clicked), app);
        gtk_grid_attach(GTK_GRID(grid), button, i % 8, i / 8, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(box), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(area), box, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

void pf_ui_noise_dialog(PFApp *app)
{
    PFDocument *doc = app ? app->active : NULL;
    if (!doc || !doc->image)
        return;

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        pf_tr("Generate Noise"), GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, pf_tr("Cancel"),
        GTK_RESPONSE_CANCEL, pf_tr("Generate"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);

    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_start(box, 20);
    gtk_widget_set_margin_end(box, 20);
    gtk_widget_set_margin_top(box, 14);
    gtk_widget_set_margin_bottom(box, 14);

    gtk_box_pack_start(GTK_BOX(box),
                       gtk_label_new(pf_tr("Generate noise across the canvas.")),
                       FALSE, FALSE, 0);

    GtkWidget *amount_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(amount_row), gtk_label_new(pf_tr("Noise amount (%)")),
                       FALSE, FALSE, 0);
    GtkWidget *amount = gtk_spin_button_new_with_range(1, 100, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(amount), 15);
    gtk_widget_set_hexpand(amount, TRUE);
    gtk_box_pack_start(GTK_BOX(amount_row), amount, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), amount_row, FALSE, FALSE, 0);

    GtkWidget *colour_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(colour_row),
                       gtk_label_new(pf_tr("Colour source")), FALSE, FALSE, 0);
    GtkWidget *mode_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode_combo),
                                   pf_tr("Palette colours"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode_combo),
                                   pf_tr("Nearest to primary"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode_combo),
                                   pf_tr("Primary + secondary"));
    gtk_combo_box_set_active(GTK_COMBO_BOX(mode_combo), PF_NOISE_NEAREST);
    gtk_widget_set_hexpand(mode_combo, TRUE);
    gtk_box_pack_start(GTK_BOX(colour_row), mode_combo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), colour_row, FALSE, FALSE, 0);

    GtkWidget *nearest_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(nearest_row),
                       gtk_label_new(pf_tr("Nearest colours")), FALSE, FALSE, 0);
    GtkWidget *nearest = gtk_spin_button_new_with_range(1, 30, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(nearest), 5);
    gtk_widget_set_hexpand(nearest, TRUE);
    gtk_box_pack_start(GTK_BOX(nearest_row), nearest, TRUE, TRUE, 0);
    GtkWidget *nearest_hint = gtk_label_new(
        pf_tr("If no count is set the closest colour is used."));
    gtk_widget_set_halign(nearest_hint, GTK_ALIGN_START);
    gtk_widget_set_opacity(nearest_hint, 0.65);
    gtk_box_pack_start(GTK_BOX(box), nearest_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), nearest_hint, FALSE, FALSE, 0);

    GtkWidget *algorithm_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(algorithm_row),
                       gtk_label_new(pf_tr("Algorithm")), FALSE, FALSE, 0);
    GtkWidget *algorithm_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(algorithm_combo),
                                   pf_tr("Uniform scatter"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(algorithm_combo),
                                   pf_tr("Smooth blobs"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(algorithm_combo),
                                   pf_tr("Voronoi cells"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(algorithm_combo),
                                   pf_tr("Turbulent clouds"));
    gtk_combo_box_set_active(GTK_COMBO_BOX(algorithm_combo), PF_NOISE_SMOOTH);
    gtk_widget_set_hexpand(algorithm_combo, TRUE);
    gtk_box_pack_start(GTK_BOX(algorithm_row), algorithm_combo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), algorithm_row, FALSE, FALSE, 0);

    GtkWidget *cell_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(cell_row),
                       gtk_label_new(pf_tr("Smoothness (cell size)")), FALSE, FALSE, 0);
    GtkWidget *cell = gtk_spin_button_new_with_range(1, 16, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(cell), 4);
    gtk_widget_set_hexpand(cell, TRUE);
    gtk_box_pack_start(GTK_BOX(cell_row), cell, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), cell_row, FALSE, FALSE, 0);

    GtkWidget *whole = gtk_radio_button_new_with_label(
        NULL, pf_tr("Whole canvas"));
    GtkWidget *selection = gtk_radio_button_new_with_label_from_widget(
        GTK_RADIO_BUTTON(whole), pf_tr("Selection only"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(whole), TRUE);
    if (!doc->sel_active)
        gtk_widget_set_sensitive(selection, FALSE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(selection), TRUE);
    gtk_box_pack_start(GTK_BOX(box), whole, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), selection, FALSE, FALSE, 0);

    NoiseDialogWidgets widgets = {
        nearest_row, nearest, cell_row, cell, algorithm_combo,
    };
    g_signal_connect(mode_combo, "changed", G_CALLBACK(on_noise_mode_changed),
                     &widgets);
    g_signal_connect(algorithm_combo, "changed",
                     G_CALLBACK(on_noise_algorithm_changed), &widgets);
    on_noise_mode_changed(GTK_COMBO_BOX(mode_combo), &widgets);
    on_noise_algorithm_changed(GTK_COMBO_BOX(algorithm_combo), &widgets);

    gtk_box_pack_start(GTK_BOX(area), box, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    GtkWidget *generate = gtk_dialog_get_widget_for_response(
        GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);
    if (generate)
        gtk_widget_grab_focus(generate);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int density = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(amount));
        bool use_selection = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(selection)) &&
                             doc->sel_active;
        PFNoiseAlgorithm algorithm = (PFNoiseAlgorithm)gtk_combo_box_get_active(
            GTK_COMBO_BOX(algorithm_combo));
        int cell_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(cell));
        int mode = gtk_combo_box_get_active(GTK_COMBO_BOX(mode_combo));
        int nearest_count = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(nearest));
        int x0 = 0;
        int y0 = 0;
        int x1 = doc->image->w - 1;
        int y1 = doc->image->h - 1;
        if (use_selection) {
            x0 = doc->sel_x0 < doc->sel_x1 ? doc->sel_x0 : doc->sel_x1;
            x1 = doc->sel_x0 > doc->sel_x1 ? doc->sel_x0 : doc->sel_x1;
            y0 = doc->sel_y0 < doc->sel_y1 ? doc->sel_y0 : doc->sel_y1;
            y1 = doc->sel_y0 > doc->sel_y1 ? doc->sel_y0 : doc->sel_y1;
        }
        PFColor colors[PF_PALETTE_MAX];
        int count = 0;
        const PFPaletteBook *book = pf_palette_book_find(app->config.palette_book);
        if (!book)
            book = pf_palette_book_at(0);
        if (mode == PF_NOISE_PALETTE && book) {
            for (int i = 0; i < book->count && count < PF_PALETTE_MAX; i++) {
                colors[count] = book->colors[i];
                colors[count].a = 255;
                count++;
            }
        } else if (mode == PF_NOISE_NEAREST && book) {
            count = pf_noise_nearest_colors(book, app->primary, nearest_count,
                                            colors, PF_PALETTE_MAX);
        }
        if (count == 0 || mode == PF_NOISE_EXPLICIT) {
            count = 0;
            colors[count] = app->primary;
            colors[count].a = 255;
            count++;
            if (app->secondary.a > 0 && !pf_color_eq(app->secondary, app->primary)) {
                colors[count] = app->secondary;
                colors[count].a = 255;
                count++;
            }
        }
        pf_document_push_undo(doc);
        int painted = pf_noise_generate_ex(
            doc->image, x0, y0, x1, y1, colors, count, density, algorithm,
            cell_size, (uint32_t)g_random_int());
        pf_document_mark_dirty(doc);
        if (doc->canvas)
            pf_canvas_refresh(PF_CANVAS(doc->canvas));
        pf_ui_update_actions(app);
        char *message = g_strdup_printf(pf_tr("Noise: %d px scattered"), painted);
        pf_ui_update_status(app, message);
        g_free(message);
    }
    gtk_widget_destroy(dialog);
}

static GtkWidget *new_file_chooser(PFApp *app, const char *title,
                                   GtkFileChooserAction action,
                                   const char *accept_label)
{
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        title, GTK_WINDOW(app->window), action, pf_tr("Cancel"), GTK_RESPONSE_CANCEL,
        accept_label, GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_local_only(GTK_FILE_CHOOSER(dialog), TRUE);

    GtkFileFilter *tga = gtk_file_filter_new();
    gtk_file_filter_set_name(tga, pf_tr("TGA projects (*.tga)"));
    gtk_file_filter_add_pattern(tga, "*.tga");
    gtk_file_filter_add_pattern(tga, "*.TGA");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), tga);

    GtkFileFilter *images = gtk_file_filter_new();
    gtk_file_filter_set_name(images, pf_tr("Images (*.png, *.jpg, *.webp)"));
    gtk_file_filter_add_pattern(images, "*.png");
    gtk_file_filter_add_pattern(images, "*.PNG");
    gtk_file_filter_add_pattern(images, "*.jpg");
    gtk_file_filter_add_pattern(images, "*.JPG");
    gtk_file_filter_add_pattern(images, "*.jpeg");
    gtk_file_filter_add_pattern(images, "*.JPEG");
    gtk_file_filter_add_pattern(images, "*.webp");
    gtk_file_filter_add_pattern(images, "*.WEBP");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), images);

    GtkFileFilter *all = gtk_file_filter_new();
    gtk_file_filter_set_name(all, pf_tr("All files"));
    gtk_file_filter_add_pattern(all, "*");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), all);

    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog), pf_output_dir());
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);
    return dialog;
}

static bool ends_with_ci(const char *path, size_t length, const char *extension)
{
    size_t ext_length = strlen(extension);
    return length >= ext_length &&
           g_ascii_strncasecmp(path + length - ext_length, extension, ext_length) == 0;
}

static char *ensure_extension(const char *path, const char *extension)
{
    /* GTK's save dialog can append the selected filter's extension, so a
       name typed as "art.tga" may come back as "art.tga.tga". Collapse
       repeated trailing extensions before checking. */
    size_t length = strlen(path);
    size_t ext_length = strlen(extension);
    while (length >= ext_length * 2 &&
           ends_with_ci(path, length, extension) &&
           ends_with_ci(path, length - ext_length, extension)) {
        length -= ext_length;
    }

    char *clean = length == strlen(path) ? g_strdup(path) : g_strndup(path, length);
    if (ends_with_ci(clean, strlen(clean), extension))
        return clean;

    char *with_extension = g_strdup_printf("%s%s", clean, extension);
    g_free(clean);
    return with_extension;
}

void pf_ui_open_dialog(PFApp *app)
{
    GtkWidget *dialog = new_file_chooser(app, pf_tr("Open project or image"),
                                         GTK_FILE_CHOOSER_ACTION_OPEN, pf_tr("Open"));
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        gtk_widget_destroy(dialog);
        pf_app_open_any(app, filename);
        g_free(filename);
    } else {
        gtk_widget_destroy(dialog);
    }
}

bool pf_ui_save_as_dialog(PFApp *app, PFDocument *doc)
{
    if (!doc)
        return FALSE;

    GtkWidget *dialog = new_file_chooser(app, pf_tr("Save project as"),
                                         GTK_FILE_CHOOSER_ACTION_SAVE, pf_tr("Save"));
    char *suggested = g_strdup_printf("%s.tga", doc->title);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), suggested);
    g_free(suggested);

    bool saved = FALSE;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        char *path = ensure_extension(filename, ".tga");
        g_free(filename);
        if (pf_document_save_to(doc, path)) {
            saved = TRUE;
            pf_ui_update_status(app, pf_tr("Project saved"));
        } else {
            pf_ui_error(app, pf_tr("Could not save project"), pf_document_last_error());
        }
        g_free(path);
    }
    gtk_widget_destroy(dialog);
    return saved;
}

bool pf_ui_save_dialog(PFApp *app, PFDocument *doc)
{
    if (!doc)
        return FALSE;
    if (doc->path)
        return pf_document_save(doc);
    return pf_ui_save_as_dialog(app, doc);
}

typedef struct {
    GtkWidget *format;
    GtkWidget *quality;
    GtkWidget *quality_label;
    GtkWidget *lossless;
    GtkWidget *preview;
    GtkWidget *aspect;
    GtkWidget *scale;
    GtkWidget *info;
    PFImage *image;
    int crop_x;
    int crop_y;
    int crop_w;
    int crop_h;
    int aspect_mode; /* 0 free, 1 square, 2 4:3, 3 16:9 */
    bool dragging;
    int drag_x;
    int drag_y;
    double fit_x;
    double fit_y;
    double fit_scale;
} PFExportOptionsUi;

static double export_aspect_ratio(const PFExportOptionsUi *ui)
{
    switch (ui->aspect_mode) {
    case 1:
        return 1.0;
    case 2:
        return 4.0 / 3.0;
    case 3:
        return 16.0 / 9.0;
    default:
        return 0.0;
    }
}

static void export_preview_fit(PFExportOptionsUi *ui)
{
    GtkAllocation a;
    gtk_widget_get_allocation(ui->preview, &a);
    int w = ui->image->w;
    int h = ui->image->h;
    double sx = (a.width - 16.0) / w;
    double sy = (a.height - 16.0) / h;
    ui->fit_scale = sx < sy ? sx : sy;
    if (ui->fit_scale < 1.0)
        ui->fit_scale = 1.0;
    ui->fit_x = (a.width - w * ui->fit_scale) / 2.0;
    ui->fit_y = (a.height - h * ui->fit_scale) / 2.0;
}

static void export_preview_clamp_crop(PFExportOptionsUi *ui)
{
    if (ui->crop_w < 1) ui->crop_w = 1;
    if (ui->crop_h < 1) ui->crop_h = 1;
    if (ui->crop_x < 0) ui->crop_x = 0;
    if (ui->crop_y < 0) ui->crop_y = 0;
    if (ui->crop_x + ui->crop_w > ui->image->w)
        ui->crop_x = ui->image->w - ui->crop_w;
    if (ui->crop_y + ui->crop_h > ui->image->h)
        ui->crop_y = ui->image->h - ui->crop_h;
    if (ui->crop_x < 0) { ui->crop_w += ui->crop_x; ui->crop_x = 0; }
    if (ui->crop_y < 0) { ui->crop_h += ui->crop_y; ui->crop_y = 0; }
    if (ui->crop_w > ui->image->w) ui->crop_w = ui->image->w;
    if (ui->crop_h > ui->image->h) ui->crop_h = ui->image->h;
}

static void export_preview_set_aspect(PFExportOptionsUi *ui)
{
    double ratio = export_aspect_ratio(ui);
    if (ratio <= 0.0) {
        ui->crop_x = 0;
        ui->crop_y = 0;
        ui->crop_w = ui->image->w;
        ui->crop_h = ui->image->h;
        return;
    }
    double img_ratio = (double)ui->image->w / (double)ui->image->h;
    if (img_ratio > ratio) {
        ui->crop_h = ui->image->h;
        ui->crop_w = (int)(ui->crop_h * ratio);
    } else {
        ui->crop_w = ui->image->w;
        ui->crop_h = (int)(ui->crop_w / ratio);
    }
    export_preview_clamp_crop(ui);
    ui->crop_x = (ui->image->w - ui->crop_w) / 2;
    ui->crop_y = (ui->image->h - ui->crop_h) / 2;
}

static void export_preview_update_info(PFExportOptionsUi *ui)
{
    int pct = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui->scale));
    long long w = (long long)ui->crop_w * pct / 100;
    long long h = (long long)ui->crop_h * pct / 100;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w > PF_EXPORT_MAX_DIM || h > PF_EXPORT_MAX_DIM) {
        if (w >= h) {
            h = h * PF_EXPORT_MAX_DIM / w;
            w = PF_EXPORT_MAX_DIM;
        } else {
            w = w * PF_EXPORT_MAX_DIM / h;
            h = PF_EXPORT_MAX_DIM;
        }
    }
    char *text = g_strdup_printf(pf_tr("Crop %d x %d  ->  output %lld x %lld px"),
                                 ui->crop_w, ui->crop_h, w, h);
    gtk_label_set_text(GTK_LABEL(ui->info), text);
    g_free(text);
    gtk_widget_queue_draw(ui->preview);
}

static gboolean on_export_preview_draw(GtkWidget *widget, cairo_t *cr,
                                       gpointer data)
{
    PFExportOptionsUi *ui = data;
    GtkAllocation a;
    gtk_widget_get_allocation(widget, &a);
    cairo_set_source_rgba(cr, 0.09, 0.09, 0.12, 1.0);
    cairo_paint(cr);
    export_preview_fit(ui);
    double ix = ui->fit_x;
    double iy = ui->fit_y;
    double iw = ui->image->w * ui->fit_scale;
    double ih = ui->image->h * ui->fit_scale;
    cairo_set_source_rgba(cr, 0.16, 0.16, 0.19, 1.0);
    cairo_rectangle(cr, ix, iy, iw, ih);
    cairo_fill(cr);
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_data(
        (const guchar *)ui->image->px, GDK_COLORSPACE_RGB, TRUE, 8,
        ui->image->w, ui->image->h, ui->image->w * 4, NULL, NULL);
    if (pixbuf) {
        GdkPixbuf *scaled = gdk_pixbuf_scale_simple(
            pixbuf, (int)(iw + 0.5), (int)(ih + 0.5), GDK_INTERP_NEAREST);
        g_object_unref(pixbuf);
        if (scaled) {
            gdk_cairo_set_source_pixbuf(cr, scaled, ix, iy);
            cairo_paint(cr);
            g_object_unref(scaled);
        }
    }
    double cx = ix + ui->crop_x * ui->fit_scale;
    double cy = iy + ui->crop_y * ui->fit_scale;
    double cw = ui->crop_w * ui->fit_scale;
    double ch = ui->crop_h * ui->fit_scale;
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.45);
    cairo_rectangle(cr, ix, iy, iw, cy - iy);
    cairo_rectangle(cr, ix, cy + ch, iw, iy + ih - (cy + ch));
    cairo_rectangle(cr, ix, cy, cx - ix, ch);
    cairo_rectangle(cr, cx + cw, cy, ix + iw - (cx + cw), ch);
    cairo_fill(cr);
    double dashes[2] = {5.0, 4.0};
    cairo_set_source_rgba(cr, 1.0, 0.82, 0.35, 1.0);
    cairo_set_line_width(cr, 1.5);
    cairo_set_dash(cr, dashes, 2, 0);
    cairo_rectangle(cr, cx + 0.5, cy + 0.5, cw - 1.0, ch - 1.0);
    cairo_stroke(cr);
    cairo_set_dash(cr, NULL, 0, 0);
    return TRUE;
}

static void export_preview_map(PFExportOptionsUi *ui, double ex, double ey,
                               int *px, int *py)
{
    *px = (int)((ex - ui->fit_x) / ui->fit_scale);
    *py = (int)((ey - ui->fit_y) / ui->fit_scale);
    if (*px < 0) *px = 0;
    if (*py < 0) *py = 0;
    if (*px >= ui->image->w) *px = ui->image->w - 1;
    if (*py >= ui->image->h) *py = ui->image->h - 1;
}

static gboolean on_export_preview_press(GtkWidget *widget, GdkEventButton *event,
                                        gpointer data)
{
    PFExportOptionsUi *ui = data;
    if (event->button != 1)
        return FALSE;
    export_preview_fit(ui);
    int x, y;
    export_preview_map(ui, event->x, event->y, &x, &y);
    ui->drag_x = x;
    ui->drag_y = y;
    ui->dragging = TRUE;
    ui->crop_x = x;
    ui->crop_y = y;
    ui->crop_w = 1;
    ui->crop_h = 1;
    export_preview_update_info(ui);
    return TRUE;
}

static gboolean on_export_preview_motion(GtkWidget *widget, GdkEventMotion *event,
                                         gpointer data)
{
    PFExportOptionsUi *ui = data;
    if (!ui->dragging)
        return FALSE;
    int x, y;
    export_preview_map(ui, event->x, event->y, &x, &y);
    int x0 = MIN(ui->drag_x, x);
    int y0 = MIN(ui->drag_y, y);
    int w = abs(x - ui->drag_x) + 1;
    int h = abs(y - ui->drag_y) + 1;
    double ratio = export_aspect_ratio(ui);
    if (ratio > 0.0) {
        if ((double)w / h > ratio)
            w = (int)(h * ratio);
        else
            h = (int)(w / ratio);
        if (w < 1) w = 1;
        if (h < 1) h = 1;
    }
    ui->crop_x = x0;
    ui->crop_y = y0;
    ui->crop_w = w;
    ui->crop_h = h;
    export_preview_clamp_crop(ui);
    export_preview_update_info(ui);
    return TRUE;
}

static gboolean on_export_preview_release(GtkWidget *widget, GdkEventButton *event,
                                          gpointer data)
{
    (void)widget;
    (void)event;
    PFExportOptionsUi *ui = data;
    ui->dragging = FALSE;
    export_preview_update_info(ui);
    return TRUE;
}

static void on_export_aspect_changed(GtkComboBox *combo, gpointer data)
{
    PFExportOptionsUi *ui = data;
    ui->aspect_mode = gtk_combo_box_get_active(combo);
    export_preview_set_aspect(ui);
    export_preview_update_info(ui);
}

static void on_export_scale_changed(GtkSpinButton *spin, gpointer data)
{
    (void)spin;
    export_preview_update_info(data);
}

static void on_export_format_changed(GtkComboBox *combo, gpointer data)
{
    (void)combo;
    PFExportOptionsUi *ui = data;
    int format = gtk_combo_box_get_active(GTK_COMBO_BOX(ui->format));
    if (format < 0)
        format = 0;
    gtk_label_set_text(GTK_LABEL(ui->quality_label),
                       format == PF_EXPORT_PNG
                           ? pf_tr("Compression effort (%)")
                           : pf_tr("Quality (1-100)"));
    gtk_widget_set_sensitive(ui->lossless, format == PF_EXPORT_WEBP);
    if (format != PF_EXPORT_WEBP)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ui->lossless), FALSE);
}

static bool export_options_dialog(PFApp *app, PFDocument *doc,
                                  PFExportOptions *options, int *crop_x,
                                  int *crop_y, int *crop_w, int *crop_h,
                                  int *scale_pct)
{
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        pf_tr("Export image"), GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, pf_tr("Cancel"),
        GTK_RESPONSE_CANCEL, pf_tr("Continue"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 760, 560);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    gtk_widget_set_margin_start(outer, 14);
    gtk_widget_set_margin_end(outer, 14);
    gtk_widget_set_margin_top(outer, 10);
    gtk_widget_set_margin_bottom(outer, 6);

    PFExportOptionsUi ui = {0};
    ui.image = doc->image;
    ui.crop_x = 0;
    ui.crop_y = 0;
    ui.crop_w = doc->image->w;
    ui.crop_h = doc->image->h;

    ui.preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(ui.preview, 430, 460);
    gtk_widget_add_events(ui.preview, GDK_BUTTON_PRESS_MASK |
                                        GDK_BUTTON_RELEASE_MASK |
                                        GDK_POINTER_MOTION_MASK);
    g_signal_connect(ui.preview, "draw", G_CALLBACK(on_export_preview_draw), &ui);
    g_signal_connect(ui.preview, "button-press-event",
                     G_CALLBACK(on_export_preview_press), &ui);
    g_signal_connect(ui.preview, "motion-notify-event",
                     G_CALLBACK(on_export_preview_motion), &ui);
    g_signal_connect(ui.preview, "button-release-event",
                     G_CALLBACK(on_export_preview_release), &ui);
    GtkWidget *preview_frame = gtk_frame_new(NULL);
    gtk_container_add(GTK_CONTAINER(preview_frame), ui.preview);
    gtk_box_pack_start(GTK_BOX(outer), preview_frame, TRUE, TRUE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_widget_set_valign(grid, GTK_ALIGN_START);

    ui.format = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.format),
                                   "PNG (lossless, compressed)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.format),
                                   "JPEG (lossy)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.format),
                                   "WebP (lossy or lossless)");
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new(pf_tr("Format")), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ui.format, 1, 0, 1, 1);

    ui.quality_label = gtk_label_new(pf_tr("Quality (1-100)"));
    gtk_widget_set_halign(ui.quality_label, GTK_ALIGN_START);
    ui.quality = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 1, 100, 1);
    gtk_range_set_value(GTK_RANGE(ui.quality), 90);
    gtk_widget_set_hexpand(ui.quality, TRUE);
    gtk_grid_attach(GTK_GRID(grid), ui.quality_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ui.quality, 1, 1, 1, 1);

    ui.lossless = gtk_check_button_new_with_label(pf_tr("WebP lossless"));
    gtk_grid_attach(GTK_GRID(grid), ui.lossless, 1, 2, 1, 1);

    ui.aspect = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.aspect),
                                   pf_tr("Free crop"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.aspect),
                                   pf_tr("Square (canvas)"));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.aspect), "4:3");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui.aspect), "16:9");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.aspect), 0);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new(pf_tr("Crop aspect")), 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ui.aspect, 1, 3, 1, 1);

    ui.scale = gtk_spin_button_new_with_range(10, 1600, 10);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ui.scale), 100);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new(pf_tr("Scale (%)")), 0, 4, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ui.scale, 1, 4, 1, 1);

    ui.info = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ui.info), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(ui.info), TRUE);
    gtk_widget_set_hexpand(ui.info, TRUE);
    gtk_grid_attach(GTK_GRID(grid), ui.info, 0, 5, 2, 1);

    GtkWidget *hint = gtk_label_new(
        pf_tr("Drag on the preview to crop. Exports are capped at 4096x4096 px."));
    gtk_label_set_xalign(GTK_LABEL(hint), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(hint), TRUE);
    gtk_grid_attach(GTK_GRID(grid), hint, 0, 6, 2, 1);

    gtk_box_pack_start(GTK_BOX(outer), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(content), outer, TRUE, TRUE, 0);
    g_signal_connect(ui.format, "changed",
                     G_CALLBACK(on_export_format_changed), &ui);
    g_signal_connect(ui.aspect, "changed",
                     G_CALLBACK(on_export_aspect_changed), &ui);
    g_signal_connect(ui.scale, "value-changed",
                     G_CALLBACK(on_export_scale_changed), &ui);
    g_signal_connect(ui.scale, "changed",
                     G_CALLBACK(on_export_scale_changed), &ui);
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui.format), 0);
    on_export_format_changed(GTK_COMBO_BOX(ui.format), &ui);
    export_preview_update_info(&ui);
    gtk_widget_show_all(dialog);

    bool accepted = gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT;
    if (accepted) {
        int choice = gtk_combo_box_get_active(GTK_COMBO_BOX(ui.format));
        if (choice < 0 || choice > 2)
            choice = 0;
        options->format = (PFExportFormat)choice;
        options->quality = (int)gtk_range_get_value(GTK_RANGE(ui.quality));
        options->lossless =
            gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ui.lossless));
        *crop_x = ui.crop_x;
        *crop_y = ui.crop_y;
        *crop_w = ui.crop_w;
        *crop_h = ui.crop_h;
        *scale_pct = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ui.scale));
    }
    gtk_widget_destroy(dialog);
    return accepted;
}

bool pf_ui_export_dialog(PFApp *app, PFDocument *doc)
{
    if (!doc)
        return FALSE;

    PFExportOptions options = {PF_EXPORT_PNG, 90, false};
    int crop_x = 0, crop_y = 0, crop_w = 0, crop_h = 0, scale_pct = 100;
    if (!export_options_dialog(app, doc, &options, &crop_x, &crop_y, &crop_w,
                               &crop_h, &scale_pct))
        return FALSE;

    const char *extension = pf_export_format_extension(options.format);
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        pf_tr("Export image"), GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE, pf_tr("Cancel"), GTK_RESPONSE_CANCEL,
        pf_tr("Export"), GTK_RESPONSE_ACCEPT, NULL);
    GtkFileChooser *chooser = GTK_FILE_CHOOSER(dialog);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 900, 620);
    gtk_file_chooser_set_local_only(chooser, TRUE);
    gtk_file_chooser_set_do_overwrite_confirmation(chooser, TRUE);
    gtk_file_chooser_set_current_folder(chooser, pf_output_dir());

    GtkFileFilter *filter = gtk_file_filter_new();
    char *filter_name = g_strdup_printf("%s %s",
                                        pf_export_format_label(options.format),
                                        pf_export_format_filter(options.format));
    gtk_file_filter_set_name(filter, filter_name);
    g_free(filter_name);
    if (options.format == PF_EXPORT_JPEG) {
        gtk_file_filter_add_pattern(filter, "*.jpg");
        gtk_file_filter_add_pattern(filter, "*.jpeg");
        gtk_file_filter_add_pattern(filter, "*.JPG");
        gtk_file_filter_add_pattern(filter, "*.JPEG");
    } else {
        gtk_file_filter_add_pattern(filter,
                                    pf_export_format_filter(options.format));
    }
    gtk_file_chooser_add_filter(chooser, filter);

    char *base = doc->path ? g_path_get_basename(doc->path)
                           : g_strdup(doc->title);
    char *dot = strrchr(base, '.');
    if (dot && dot != base)
        *dot = '\0';
    char *suggested = g_strdup_printf("%s%s", base, extension);
    gtk_file_chooser_set_current_name(chooser, suggested);
    g_free(suggested);
    g_free(base);

    bool exported = FALSE;
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(chooser);
        char *path = ensure_extension(filename, extension);
        g_free(filename);
        PFImage *crop = pf_image_crop(doc->image, crop_x, crop_y, crop_w, crop_h);
        if (!crop) {
            pf_ui_error(app, pf_tr("Could not export image"),
                        pf_tr("Could not crop the image."));
        } else {
            int out_w = (int)(((long long)crop->w * scale_pct) / 100);
            int out_h = (int)(((long long)crop->h * scale_pct) / 100);
            if (out_w < 1) out_w = 1;
            if (out_h < 1) out_h = 1;
            if (out_w > PF_EXPORT_MAX_DIM || out_h > PF_EXPORT_MAX_DIM) {
                if (out_w >= out_h) {
                    out_h = (int)(((long long)out_h * PF_EXPORT_MAX_DIM) / out_w);
                    out_w = PF_EXPORT_MAX_DIM;
                } else {
                    out_w = (int)(((long long)out_w * PF_EXPORT_MAX_DIM) / out_h);
                    out_h = PF_EXPORT_MAX_DIM;
                }
            }
            PFImage *final = crop;
            if (out_w != crop->w || out_h != crop->h) {
                final = pf_image_scale(crop, out_w, out_h);
                pf_image_free(crop);
            }
            if (!final) {
                pf_ui_error(app, pf_tr("Could not export image"),
                            pf_tr("Not enough memory to scale the image."));
            } else if (pf_export_image(final, path, &options)) {
                exported = TRUE;
                char *message = g_strdup_printf(pf_tr("Exported %s (%d x %d)"),
                                                path, final->w, final->h);
                pf_ui_update_status(app, message);
                g_free(message);
            } else {
                pf_ui_error(app, pf_tr("Could not export image"),
                            pf_export_last_error());
            }
            pf_image_free(final);
        }
        g_free(path);
    }
    gtk_widget_destroy(dialog);
    return exported;
}

bool pf_ui_prompt_discard(PFApp *app, PFDocument *doc)
{
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE,
        pf_tr("Save changes to \"%s\"?"), doc->title);
    gtk_message_dialog_format_secondary_text(
        GTK_MESSAGE_DIALOG(dialog),
        pf_tr("Your changes will be lost if you close the tab without saving."));
    gtk_dialog_add_buttons(GTK_DIALOG(dialog), pf_tr("Cancel"), GTK_RESPONSE_CANCEL,
                           pf_tr("Discard"), GTK_RESPONSE_NO, pf_tr("Save"),
                           GTK_RESPONSE_YES, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_YES);
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    if (response == GTK_RESPONSE_YES)
        return pf_ui_save_dialog(app, doc);
    return response == GTK_RESPONSE_NO;
}

static gboolean menu_destroy_idle(gpointer data) {
    gtk_widget_destroy(GTK_WIDGET(data));
    return G_SOURCE_REMOVE;
}

static void on_canvas_menu_deactivate(GtkMenu *menu, gpointer user_data) {
    (void)user_data;
    g_idle_add(menu_destroy_idle, menu);
}

static void on_canvas_menu_activate(GtkMenuItem *item, gpointer user_data) {
    PFApp *app = user_data;
    const char *action = g_object_get_data(G_OBJECT(item), "pf-action");
    if (!action || !app || !app->application) {
        return;
    }
    g_action_group_activate_action(G_ACTION_GROUP(app->application), action,
                                   NULL);
}

void pf_ui_show_canvas_menu(PFApp *app, GdkEventButton *event)
{
    if (!app || !app->window)
        return;
    PFDocument *doc = app->active;
    GtkWidget *menu = gtk_menu_new();
    /* A popup menu is not part of the window hierarchy, so it cannot resolve
     * "app.*" actions on its own.  Attach it to the window and give it the
     * application action group explicitly. */
    gtk_menu_attach_to_widget(GTK_MENU(menu), app->window, NULL);
    if (app->application) {
        gtk_widget_insert_action_group(menu, "app",
                                       G_ACTION_GROUP(app->application));
    }

    struct MenuSpec {
        const char *label;
        const char *action;
        bool sensitive;
        bool separator;
    } specs[] = {
        {"Undo", "undo", doc && doc->undo_count > 0, false},
        {"Redo", "redo", doc && doc->redo_count > 0, false},
        {NULL, NULL, false, true},
        {"Select all", "select-all", doc != NULL, false},
        {"Cancel selection", "select-none", doc && doc->sel_active, false},
        {"Fill selection", "fill-selection", doc && doc->sel_active, false},
        {"Fill selection by colour...", "fill-selection-color",
         doc && doc->sel_active, false},
        {"Crop to selection", "crop", doc && doc->sel_active, false},
        {"Generate noise...", "noise", doc != NULL, false},
        {NULL, NULL, false, true},
        {"Zoom in", "zoom-in", app->zoom < 32, false},
        {"Zoom out", "zoom-out", app->zoom > 1, false},
        {NULL, NULL, false, true},
        {"Save", "save", doc != NULL, false},
        {"Export image...", "export", doc != NULL, false},
    };

    for (size_t i = 0; i < G_N_ELEMENTS(specs); i++) {
        if (specs[i].separator) {
            gtk_menu_shell_append(GTK_MENU_SHELL(menu),
                                  gtk_separator_menu_item_new());
            continue;
        }
        GtkWidget *item = gtk_menu_item_new_with_label(pf_tr(specs[i].label));
        g_object_set_data(G_OBJECT(item), "pf-action", (gpointer)specs[i].action);
        g_signal_connect(item, "activate", G_CALLBACK(on_canvas_menu_activate),
                         app);
        gtk_widget_set_sensitive(item, specs[i].sensitive);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    }

    g_signal_connect(menu, "deactivate",
                     G_CALLBACK(on_canvas_menu_deactivate), NULL);
    gtk_widget_show_all(menu);
    gtk_menu_popup_at_pointer(GTK_MENU(menu), (const GdkEvent *)event);
}
