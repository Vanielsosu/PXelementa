#define _DEFAULT_SOURCE
/*
 * PXelementa - native GTK3 preferences dialog.
 *
 * Replaces the former C#/.NET GtkSharp settings application with an
 * in-process GTK3 dialog (General, Palettes, Shortcuts) that saves directly
 * to settings.json and applies changes immediately to the running editor.
 */
#include "pf_settings.h"

#include <ctype.h>
#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pf_app.h"
#include "pf_config.h"
#include "pf_hotkeys.h"
#include "pf_i18n.h"
#include "pf_image.h"
#include "pf_palette.h"
#include "pf_ui.h"

#define PF_CUSTOM_COLOR_MAX 30

typedef struct {
    char name[48];
    char colors[PF_CUSTOM_COLOR_MAX][8];
    int count;
} CustomPaletteEntry;

typedef struct {
    PFApp *app;
    GtkWidget *dialog;
    PFConfig draft;
    bool lock_signals;

    /* General tab */
    GtkWidget *lang_combo;
    GtkWidget *grid_combo;
    GtkWidget *brush_spin;
    GtkWidget *zoom_spin;
    GtkWidget *grid_check;
    GtkWidget *checker_light_entry;
    GtkWidget *checker_dark_entry;
    GtkWidget *checker_preview;
    GtkWidget *win_w_spin;
    GtkWidget *win_h_spin;

    /* Palettes tab */
    GtkWidget *palette_book_combo;
    GtkWidget *palette_preview;
    GtkWidget *custom_combo;
    GtkWidget *custom_name_entry;
    GtkWidget *custom_swatches;
    GtkWidget *custom_color_btn;
    GtkWidget *custom_status;
    CustomPaletteEntry custom[PF_PALETTE_CUSTOM_MAX];
    int custom_count;
    int editing_index;
    char editing_colors[PF_CUSTOM_COLOR_MAX][8];
    int editing_color_count;

    /* Shortcuts tab */
    GtkWidget *hotkey_buttons[PF_HOTKEY_COUNT];
    GtkWidget *hotkey_status;
    int capturing_index;
    char capture_prev[64];
} PFSettingsState;

static const int k_grid_presets[3] = {16, 32, 64};

/* ------------------------------------------------------------------ */
/* Custom palette helpers                                              */
/* ------------------------------------------------------------------ */

static bool custom_name_valid(const char *name)
{
    if (!name)
        return false;
    size_t len = strlen(name);
    if (len == 0 || len > 31)
        return false;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c < 32 || c == '=' || c == ',' || c == ';' || c == '"' || c == '\\')
            return false;
    }
    return true;
}

static bool hex6_valid(const char *s)
{
    if (!s || strlen(s) != 7 || s[0] != '#')
        return false;
    for (int i = 1; i < 7; i++) {
        if (!isxdigit((unsigned char)s[i]))
            return false;
    }
    return true;
}

static void parse_custom_entries(const char *encoded, PFSettingsState *st)
{
    st->custom_count = 0;
    if (!encoded || !*encoded)
        return;

    char copy[2048];
    snprintf(copy, sizeof(copy), "%s", encoded);
    char *save_entry = NULL;
    for (char *entry = strtok_r(copy, ";", &save_entry);
         entry && st->custom_count < PF_PALETTE_CUSTOM_MAX;
         entry = strtok_r(NULL, ";", &save_entry)) {
        char *eq = strchr(entry, '=');
        if (!eq)
            continue;
        *eq = '\0';
        char *name = g_strstrip(entry);
        if (!custom_name_valid(name))
            continue;

        CustomPaletteEntry item;
        memset(&item, 0, sizeof(item));
        snprintf(item.name, sizeof(item.name), "%s", name);

        char *save_col = NULL;
        for (char *tok = strtok_r(eq + 1, ",", &save_col);
             tok && item.count < PF_CUSTOM_COLOR_MAX;
             tok = strtok_r(NULL, ",", &save_col)) {
            char *trimmed = g_strstrip(tok);
            bool ok = false;
            PFColor c = pf_color_from_hex(trimmed, &ok);
            if (ok) {
                pf_color_to_hex(c, item.colors[item.count]);
                item.count++;
            }
        }
        if (item.count >= 2) {
            st->custom[st->custom_count++] = item;
        }
    }
}

static void encode_custom_entries(const PFSettingsState *st, char *out, size_t cap)
{
    if (!out || cap == 0)
        return;
    out[0] = '\0';
    for (int i = 0; i < st->custom_count; i++) {
        if (i > 0)
            g_strlcat(out, ";", cap);
        g_strlcat(out, st->custom[i].name, cap);
        g_strlcat(out, "=", cap);
        for (int k = 0; k < st->custom[i].count; k++) {
            if (k > 0)
                g_strlcat(out, ",", cap);
            g_strlcat(out, st->custom[i].colors[k], cap);
        }
    }
}

/* ------------------------------------------------------------------ */
/* UI layout helpers                                                   */
/* ------------------------------------------------------------------ */

static GtkWidget *new_page_grid(void)
{
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_widget_set_margin_start(grid, 16);
    gtk_widget_set_margin_end(grid, 16);
    gtk_widget_set_margin_top(grid, 14);
    gtk_widget_set_margin_bottom(grid, 14);
    gtk_widget_set_hexpand(grid, TRUE);
    return grid;
}

static GtkWidget *wrap_scrolled(GtkWidget *child)
{
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), child);
    return scroll;
}

static void add_section(GtkWidget *grid, int *row, const char *title)
{
    GtkWidget *label = gtk_label_new(pf_tr(title));
    gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
    gtk_widget_set_margin_top(label, *row > 0 ? 10 : 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(label), "pf-section");
    gtk_grid_attach(GTK_GRID(grid), label, 0, *row, 2, 1);
    (*row)++;
}

static void add_labeled_row(GtkWidget *grid, int *row, const char *key,
                            GtkWidget *widget)
{
    GtkWidget *label = gtk_label_new(pf_tr(key));
    gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_grid_attach(GTK_GRID(grid), label, 0, *row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), widget, 1, *row, 1, 1);
    (*row)++;
}

static void add_full_row(GtkWidget *grid, int *row, GtkWidget *widget)
{
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_grid_attach(GTK_GRID(grid), widget, 0, *row, 2, 1);
    (*row)++;
}

/* ------------------------------------------------------------------ */
/* General tab callbacks                                               */
/* ------------------------------------------------------------------ */

static void on_lang_changed(GtkComboBox *combo, gpointer data)
{
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    int idx = gtk_combo_box_get_active(combo);
    if (idx < 0 || idx >= PF_LANGUAGE_COUNT)
        idx = 0;
    g_strlcpy(st->draft.language, pf_ui_language_code(idx),
              sizeof(st->draft.language));
}

static void on_grid_preset_changed(GtkComboBox *combo, gpointer data)
{
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    int idx = gtk_combo_box_get_active(combo);
    if (idx >= 0 && idx < 3)
        st->draft.default_grid = k_grid_presets[idx];
}

static void on_brush_spin_changed(GtkSpinButton *spin, gpointer data)
{
    PFSettingsState *st = data;
    if (!st->lock_signals)
        st->draft.default_brush = gtk_spin_button_get_value_as_int(spin);
}

static void on_zoom_spin_changed(GtkSpinButton *spin, gpointer data)
{
    PFSettingsState *st = data;
    if (!st->lock_signals)
        st->draft.zoom = gtk_spin_button_get_value_as_int(spin);
}

static void on_show_grid_toggled(GtkToggleButton *btn, gpointer data)
{
    PFSettingsState *st = data;
    if (!st->lock_signals)
        st->draft.show_grid = gtk_toggle_button_get_active(btn);
}

static void on_win_w_changed(GtkSpinButton *spin, gpointer data)
{
    PFSettingsState *st = data;
    if (!st->lock_signals)
        st->draft.window_width = gtk_spin_button_get_value_as_int(spin);
}

static void on_win_h_changed(GtkSpinButton *spin, gpointer data)
{
    PFSettingsState *st = data;
    if (!st->lock_signals)
        st->draft.window_height = gtk_spin_button_get_value_as_int(spin);
}

static void on_checker_light_changed(GtkEditable *editable, gpointer data)
{
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    const char *text = gtk_entry_get_text(GTK_ENTRY(editable));
    if (hex6_valid(text)) {
        char *upper = g_ascii_strup(text, -1);
        g_strlcpy(st->draft.checker_light, upper, sizeof(st->draft.checker_light));
        g_free(upper);
        if (st->checker_preview)
            gtk_widget_queue_draw(st->checker_preview);
    }
}

static void on_checker_dark_changed(GtkEditable *editable, gpointer data)
{
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    const char *text = gtk_entry_get_text(GTK_ENTRY(editable));
    if (hex6_valid(text)) {
        char *upper = g_ascii_strup(text, -1);
        g_strlcpy(st->draft.checker_dark, upper, sizeof(st->draft.checker_dark));
        g_free(upper);
        if (st->checker_preview)
            gtk_widget_queue_draw(st->checker_preview);
    }
}

static gboolean draw_checker_preview(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    PFSettingsState *st = data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);

    bool ok_l = false, ok_d = false;
    PFColor light = pf_color_from_hex(st->draft.checker_light, &ok_l);
    PFColor dark = pf_color_from_hex(st->draft.checker_dark, &ok_d);
    if (!ok_l)
        light = pf_color_rgba(0x3A, 0x3A, 0x40, 255);
    if (!ok_d)
        dark = pf_color_rgba(0x24, 0x24, 0x29, 255);

    const int tile = 14;
    for (int y = 0; y < alloc.height; y += tile) {
        for (int x = 0; x < alloc.width; x += tile) {
            bool is_light = (((x / tile) + (y / tile)) % 2) == 0;
            PFColor c = is_light ? light : dark;
            cairo_set_source_rgb(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0);
            cairo_rectangle(cr, x, y, tile, tile);
            cairo_fill(cr);
        }
    }
    return TRUE;
}

static GtkWidget *build_general_page(PFSettingsState *st)
{
    GtkWidget *grid = new_page_grid();
    int row = 0;

    st->lang_combo = gtk_combo_box_text_new();
    for (int i = 0; i < PF_LANGUAGE_COUNT; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(st->lang_combo),
                                       pf_ui_language_native_name(i));
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(st->lang_combo),
                             pf_language_index(st->draft.language));
    g_signal_connect(st->lang_combo, "changed", G_CALLBACK(on_lang_changed), st);
    add_labeled_row(grid, &row, "Language", st->lang_combo);

    add_section(grid, &row, "CANVAS DEFAULTS");

    st->grid_combo = gtk_combo_box_text_new();
    int grid_active = 1;
    for (int i = 0; i < 3; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d x %d", k_grid_presets[i], k_grid_presets[i]);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(st->grid_combo), buf);
        if (k_grid_presets[i] == st->draft.default_grid)
            grid_active = i;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(st->grid_combo), grid_active);
    g_signal_connect(st->grid_combo, "changed",
                     G_CALLBACK(on_grid_preset_changed), st);
    add_labeled_row(grid, &row, "Default canvas size", st->grid_combo);

    st->brush_spin = gtk_spin_button_new_with_range(1, 8, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->brush_spin),
                              st->draft.default_brush);
    g_signal_connect(st->brush_spin, "value-changed",
                     G_CALLBACK(on_brush_spin_changed), st);
    add_labeled_row(grid, &row, "Default brush size (1-8)", st->brush_spin);

    st->zoom_spin = gtk_spin_button_new_with_range(1, 32, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->zoom_spin), st->draft.zoom);
    g_signal_connect(st->zoom_spin, "value-changed",
                     G_CALLBACK(on_zoom_spin_changed), st);
    add_labeled_row(grid, &row, "Default zoom (1-32)", st->zoom_spin);

    st->grid_check = gtk_check_button_new_with_label(pf_tr("Show pixel grid"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(st->grid_check),
                                 st->draft.show_grid);
    g_signal_connect(st->grid_check, "toggled",
                     G_CALLBACK(on_show_grid_toggled), st);
    add_full_row(grid, &row, st->grid_check);

    add_section(grid, &row, "TRANSPARENCY CHECKERBOARD");

    st->checker_light_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(st->checker_light_entry), 7);
    gtk_entry_set_text(GTK_ENTRY(st->checker_light_entry), st->draft.checker_light);
    g_signal_connect(st->checker_light_entry, "changed",
                     G_CALLBACK(on_checker_light_changed), st);
    add_labeled_row(grid, &row, "Light square (#RRGGBB)", st->checker_light_entry);

    st->checker_dark_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(st->checker_dark_entry), 7);
    gtk_entry_set_text(GTK_ENTRY(st->checker_dark_entry), st->draft.checker_dark);
    g_signal_connect(st->checker_dark_entry, "changed",
                     G_CALLBACK(on_checker_dark_changed), st);
    add_labeled_row(grid, &row, "Dark square (#RRGGBB)", st->checker_dark_entry);

    st->checker_preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(st->checker_preview, -1, 28);
    g_signal_connect(st->checker_preview, "draw",
                     G_CALLBACK(draw_checker_preview), st);
    add_full_row(grid, &row, st->checker_preview);

    add_section(grid, &row, "WINDOW");

    st->win_w_spin = gtk_spin_button_new_with_range(800, 3840, 10);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->win_w_spin),
                              st->draft.window_width);
    g_signal_connect(st->win_w_spin, "value-changed",
                     G_CALLBACK(on_win_w_changed), st);
    add_labeled_row(grid, &row, "Default width", st->win_w_spin);

    st->win_h_spin = gtk_spin_button_new_with_range(560, 2160, 10);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->win_h_spin),
                              st->draft.window_height);
    g_signal_connect(st->win_h_spin, "value-changed",
                     G_CALLBACK(on_win_h_changed), st);
    add_labeled_row(grid, &row, "Default height", st->win_h_spin);

    add_section(grid, &row, "OUTPUT FOLDER");
    GtkWidget *out_label = gtk_label_new(pf_output_dir());
    gtk_label_set_xalign(GTK_LABEL(out_label), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(out_label), TRUE);
    gtk_label_set_selectable(GTK_LABEL(out_label), TRUE);
    add_full_row(grid, &row, out_label);

    GtkWidget *out_hint = gtk_label_new(
        pf_tr("PNG and TGA projects are saved here by default."));
    gtk_label_set_xalign(GTK_LABEL(out_hint), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(out_hint), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(out_hint),
                                "pf-welcome-hint");
    add_full_row(grid, &row, out_hint);

    return wrap_scrolled(grid);
}

/* ------------------------------------------------------------------ */
/* Palettes tab                                                        */
/* ------------------------------------------------------------------ */

static void rebuild_custom_swatches(PFSettingsState *st);

static const char *selected_book_name(const PFSettingsState *st)
{
    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(st->palette_book_combo));
    if (idx < 0)
        return NULL;
    if (idx < pf_palette_builtin_count)
        return pf_palette_books[idx].name;
    int ci = idx - pf_palette_builtin_count;
    if (ci >= 0 && ci < st->custom_count)
        return st->custom[ci].name;
    return NULL;
}

static void fill_palette_book_combo(PFSettingsState *st, const char *selected)
{
    st->lock_signals = true;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(st->palette_book_combo));
    int active = 0;
    for (int i = 0; i < pf_palette_builtin_count; i++) {
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(st->palette_book_combo),
            pf_palette_books[i].name);
        if (selected && strcmp(pf_palette_books[i].name, selected) == 0)
            active = i;
    }
    for (int i = 0; i < st->custom_count; i++) {
        char *label = g_strdup_printf("%s  (custom)", st->custom[i].name);
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(st->palette_book_combo), label);
        g_free(label);
        if (selected && strcmp(st->custom[i].name, selected) == 0)
            active = pf_palette_builtin_count + i;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(st->palette_book_combo), active);
    st->lock_signals = false;
}

static void on_palette_book_changed(GtkComboBox *combo, gpointer data)
{
    (void)combo;
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    const char *name = selected_book_name(st);
    if (name)
        g_strlcpy(st->draft.palette_book, name, sizeof(st->draft.palette_book));
    if (st->palette_preview)
        gtk_widget_queue_draw(st->palette_preview);
}

static gboolean draw_palette_preview(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    PFSettingsState *st = data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);

    cairo_set_source_rgb(cr, 0.10, 0.10, 0.13);
    cairo_paint(cr);

    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(st->palette_book_combo));
    if (idx < 0)
        return TRUE;

    const int cell = 22;
    const int gap = 3;
    int count = 0;
    PFColor colors[PF_PALETTE_MAX];

    if (idx < pf_palette_builtin_count) {
        const PFPaletteBook *book = &pf_palette_books[idx];
        count = book->count;
        for (int i = 0; i < count && i < PF_PALETTE_MAX; i++)
            colors[i] = book->colors[i];
    } else {
        int ci = idx - pf_palette_builtin_count;
        if (ci >= 0 && ci < st->custom_count) {
            count = st->custom[ci].count;
            for (int i = 0; i < count && i < PF_CUSTOM_COLOR_MAX; i++)
                colors[i] = pf_color_from_hex(st->custom[ci].colors[i], NULL);
        }
    }

    for (int i = 0; i < count; i++) {
        int col = i % 10;
        int row = i / 10;
        int x = 6 + col * (cell + gap);
        int y = 4 + row * (cell + gap);
        if (x + cell > alloc.width)
            continue;
        cairo_set_source_rgb(cr, colors[i].r / 255.0, colors[i].g / 255.0,
                             colors[i].b / 255.0);
        cairo_rectangle(cr, x, y, cell, cell);
        cairo_fill(cr);
    }
    return TRUE;
}

static gboolean draw_custom_swatch_cb(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    (void)widget;
    const char *hex = data;
    PFColor c = pf_color_from_hex(hex, NULL);
    cairo_set_source_rgb(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0);
    cairo_rectangle(cr, 0, 0, 24, 24);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.09, 0.09, 0.11);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, 23, 23);
    cairo_stroke(cr);
    return TRUE;
}

static void on_remove_custom_swatch(GtkButton *btn, gpointer data)
{
    PFSettingsState *st = data;
    int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "pf-swatch-idx"));
    if (idx < 0 || idx >= st->editing_color_count)
        return;
    for (int i = idx; i + 1 < st->editing_color_count; i++)
        memcpy(st->editing_colors[i], st->editing_colors[i + 1], 8);
    st->editing_color_count--;
    rebuild_custom_swatches(st);
    gtk_label_set_text(GTK_LABEL(st->custom_status), pf_tr("Colour removed."));
}

static void rebuild_custom_swatches(PFSettingsState *st)
{
    GList *children = gtk_container_get_children(GTK_CONTAINER(st->custom_swatches));
    for (GList *it = children; it; it = it->next)
        gtk_widget_destroy(GTK_WIDGET(it->data));
    g_list_free(children);

    for (int i = 0; i < st->editing_color_count; i++) {
        GtkWidget *swatch = gtk_drawing_area_new();
        gtk_widget_set_size_request(swatch, 24, 24);
        g_signal_connect(swatch, "draw", G_CALLBACK(draw_custom_swatch_cb),
                         st->editing_colors[i]);
        GtkWidget *btn = gtk_button_new();
        gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
        gtk_container_add(GTK_CONTAINER(btn), swatch);
        gtk_widget_set_tooltip_text(btn, pf_tr("Remove colour"));
        g_object_set_data(G_OBJECT(btn), "pf-swatch-idx", GINT_TO_POINTER(i));
        g_signal_connect(btn, "clicked", G_CALLBACK(on_remove_custom_swatch), st);
        gtk_container_add(GTK_CONTAINER(st->custom_swatches), btn);
    }
    gtk_widget_show_all(st->custom_swatches);
}

static void load_editor_from_selection(PFSettingsState *st)
{
    st->editing_color_count = 0;
    if (st->editing_index >= 0 && st->editing_index < st->custom_count) {
        const CustomPaletteEntry *e = &st->custom[st->editing_index];
        gtk_entry_set_text(GTK_ENTRY(st->custom_name_entry), e->name);
        st->editing_color_count = e->count;
        for (int i = 0; i < e->count; i++)
            memcpy(st->editing_colors[i], e->colors[i], 8);
    } else {
        gtk_entry_set_text(GTK_ENTRY(st->custom_name_entry), "");
    }
    rebuild_custom_swatches(st);
}

static void load_custom_combo(PFSettingsState *st)
{
    st->lock_signals = true;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(st->custom_combo));
    for (int i = 0; i < st->custom_count; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(st->custom_combo),
                                       st->custom[i].name);
    }
    if (st->custom_count == 0) {
        st->editing_index = -1;
        gtk_combo_box_set_active(GTK_COMBO_BOX(st->custom_combo), -1);
    } else {
        if (st->editing_index < 0 || st->editing_index >= st->custom_count)
            st->editing_index = 0;
        gtk_combo_box_set_active(GTK_COMBO_BOX(st->custom_combo),
                                 st->editing_index);
    }
    st->lock_signals = false;
    load_editor_from_selection(st);
}

static void on_new_custom_palette(GtkButton *btn, gpointer data)
{
    (void)btn;
    PFSettingsState *st = data;
    st->lock_signals = true;
    st->editing_index = -1;
    gtk_combo_box_set_active(GTK_COMBO_BOX(st->custom_combo), -1);
    st->lock_signals = false;
    gtk_entry_set_text(GTK_ENTRY(st->custom_name_entry), "");
    st->editing_color_count = 2;
    g_strlcpy(st->editing_colors[0], "#000000", 8);
    g_strlcpy(st->editing_colors[1], "#FFFFFF", 8);
    rebuild_custom_swatches(st);
    gtk_label_set_text(GTK_LABEL(st->custom_status),
                       pf_tr("Edit an existing custom palette or create a new one."));
}

static void on_custom_combo_changed(GtkComboBox *combo, gpointer data)
{
    PFSettingsState *st = data;
    if (st->lock_signals)
        return;
    int idx = gtk_combo_box_get_active(combo);
    if (idx < 0 || idx >= st->custom_count) {
        on_new_custom_palette(NULL, st);
        return;
    }
    st->editing_index = idx;
    load_editor_from_selection(st);
}

static void on_add_custom_color(GtkColorButton *btn, gpointer data)
{
    PFSettingsState *st = data;
    if (st->editing_color_count >= PF_CUSTOM_COLOR_MAX) {
        gtk_label_set_text(GTK_LABEL(st->custom_status),
                           pf_tr("A custom palette needs a name and 2-30 colours."));
        return;
    }
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(btn), &rgba);
    PFColor c = pf_color_rgba((uint8_t)lround(rgba.red * 255.0),
                              (uint8_t)lround(rgba.green * 255.0),
                              (uint8_t)lround(rgba.blue * 255.0), 255);
    char hex[8];
    pf_color_to_hex(c, hex);
    for (int i = 0; i < st->editing_color_count; i++) {
        if (strcmp(st->editing_colors[i], hex) == 0) {
            gtk_label_set_text(GTK_LABEL(st->custom_status), hex);
            return;
        }
    }
    memcpy(st->editing_colors[st->editing_color_count++], hex, 8);
    gtk_label_set_text(GTK_LABEL(st->custom_status), hex);
    rebuild_custom_swatches(st);
}

static void on_save_custom_palette(GtkWidget *widget, gpointer data)
{
    (void)widget;
    PFSettingsState *st = data;
    char *name = g_strdup(gtk_entry_get_text(GTK_ENTRY(st->custom_name_entry)));
    g_strstrip(name);

    if (!custom_name_valid(name) || st->editing_color_count < 2 ||
        st->editing_color_count > PF_CUSTOM_COLOR_MAX) {
        gtk_label_set_text(GTK_LABEL(st->custom_status),
                           pf_tr("A custom palette needs a name and 2-30 colours."));
        g_free(name);
        return;
    }
    for (int i = 0; i < pf_palette_builtin_count; i++) {
        if (g_ascii_strcasecmp(pf_palette_books[i].name, name) == 0) {
            gtk_label_set_text(GTK_LABEL(st->custom_status),
                               pf_tr("That palette name is already used."));
            g_free(name);
            return;
        }
    }
    for (int i = 0; i < st->custom_count; i++) {
        if (i != st->editing_index &&
            g_ascii_strcasecmp(st->custom[i].name, name) == 0) {
            gtk_label_set_text(GTK_LABEL(st->custom_status),
                               pf_tr("That palette name is already used."));
            g_free(name);
            return;
        }
    }

    CustomPaletteEntry item;
    memset(&item, 0, sizeof(item));
    g_strlcpy(item.name, name, sizeof(item.name));
    item.count = st->editing_color_count;
    for (int i = 0; i < item.count; i++)
        memcpy(item.colors[i], st->editing_colors[i], 8);

    if (st->editing_index >= 0 && st->editing_index < st->custom_count) {
        st->custom[st->editing_index] = item;
    } else {
        if (st->custom_count >= PF_PALETTE_CUSTOM_MAX) {
            char *msg = g_strdup_printf("%s (max %d)", pf_tr("Custom palettes"),
                                        PF_PALETTE_CUSTOM_MAX);
            gtk_label_set_text(GTK_LABEL(st->custom_status), msg);
            g_free(msg);
            g_free(name);
            return;
        }
        st->editing_index = st->custom_count;
        st->custom[st->custom_count++] = item;
    }

    encode_custom_entries(st, st->draft.custom_palettes,
                          sizeof(st->draft.custom_palettes));
    g_strlcpy(st->draft.palette_book, name, sizeof(st->draft.palette_book));
    fill_palette_book_combo(st, name);
    load_custom_combo(st);
    gtk_label_set_text(GTK_LABEL(st->custom_status), name);
    gtk_widget_queue_draw(st->palette_preview);
    g_free(name);
}

static void on_delete_custom_palette(GtkButton *btn, gpointer data)
{
    (void)btn;
    PFSettingsState *st = data;
    if (st->editing_index < 0 || st->editing_index >= st->custom_count)
        return;
    for (int i = st->editing_index; i + 1 < st->custom_count; i++)
        st->custom[i] = st->custom[i + 1];
    st->custom_count--;
    encode_custom_entries(st, st->draft.custom_palettes,
                          sizeof(st->draft.custom_palettes));
    fill_palette_book_combo(st, st->draft.palette_book);
    load_custom_combo(st);
    gtk_widget_queue_draw(st->palette_preview);
}

static GtkWidget *build_palettes_page(PFSettingsState *st)
{
    GtkWidget *grid = new_page_grid();
    int row = 0;

    add_section(grid, &row, "COLOUR BOOK");
    st->palette_book_combo = gtk_combo_box_text_new();
    fill_palette_book_combo(st, st->draft.palette_book);
    g_signal_connect(st->palette_book_combo, "changed",
                     G_CALLBACK(on_palette_book_changed), st);
    add_labeled_row(grid, &row, "Palette book", st->palette_book_combo);

    st->palette_preview = gtk_drawing_area_new();
    gtk_widget_set_size_request(st->palette_preview, -1, 76);
    g_signal_connect(st->palette_preview, "draw",
                     G_CALLBACK(draw_palette_preview), st);
    add_full_row(grid, &row, st->palette_preview);

    GtkWidget *cap_hint = gtk_label_new(pf_tr("All books use at most 30 shades."));
    gtk_label_set_xalign(GTK_LABEL(cap_hint), 0.0f);
    gtk_style_context_add_class(gtk_widget_get_style_context(cap_hint),
                                "pf-welcome-hint");
    add_full_row(grid, &row, cap_hint);

    add_section(grid, &row, "CUSTOM PALETTES");

    GtkWidget *custom_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    st->custom_combo = gtk_combo_box_text_new();
    g_signal_connect(st->custom_combo, "changed",
                     G_CALLBACK(on_custom_combo_changed), st);
    gtk_box_pack_start(GTK_BOX(custom_box), st->custom_combo, FALSE, FALSE, 0);

    GtkWidget *name_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(name_row), gtk_label_new(pf_tr("Name")),
                       FALSE, FALSE, 0);
    st->custom_name_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(st->custom_name_entry), 31);
    g_signal_connect(st->custom_name_entry, "activate",
                     G_CALLBACK(on_save_custom_palette), st);
    gtk_box_pack_start(GTK_BOX(name_row), st->custom_name_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(custom_box), name_row, FALSE, FALSE, 0);

    st->custom_swatches = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(st->custom_swatches),
                                    GTK_SELECTION_NONE);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(st->custom_swatches), TRUE);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(st->custom_swatches), 12);
    gtk_box_pack_start(GTK_BOX(custom_box), st->custom_swatches, FALSE, FALSE, 0);

    GtkWidget *col_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    st->custom_color_btn = gtk_color_button_new();
    gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(st->custom_color_btn), FALSE);
    gtk_color_button_set_title(GTK_COLOR_BUTTON(st->custom_color_btn),
                               pf_tr("Add colour"));
    g_signal_connect(st->custom_color_btn, "color-set",
                     G_CALLBACK(on_add_custom_color), st);
    gtk_box_pack_start(GTK_BOX(col_row), st->custom_color_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(col_row), gtk_label_new(pf_tr("Add colour")),
                       FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(custom_box), col_row, FALSE, FALSE, 0);

    GtkWidget *btn_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *new_btn = gtk_button_new_with_label(pf_tr("New palette"));
    g_signal_connect(new_btn, "clicked", G_CALLBACK(on_new_custom_palette), st);
    GtkWidget *save_btn = gtk_button_new_with_label(pf_tr("Save custom palette"));
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_save_custom_palette), st);
    GtkWidget *del_btn = gtk_button_new_with_label(pf_tr("Delete palette"));
    g_signal_connect(del_btn, "clicked", G_CALLBACK(on_delete_custom_palette), st);
    gtk_box_pack_start(GTK_BOX(btn_row), new_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), save_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), del_btn, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(custom_box), btn_row, FALSE, FALSE, 0);

    st->custom_status = gtk_label_new(
        pf_tr("Edit an existing custom palette or create a new one."));
    gtk_label_set_xalign(GTK_LABEL(st->custom_status), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(st->custom_status), TRUE);
    gtk_box_pack_start(GTK_BOX(custom_box), st->custom_status, FALSE, FALSE, 0);

    add_full_row(grid, &row, custom_box);
    load_custom_combo(st);

    return wrap_scrolled(grid);
}

/* ------------------------------------------------------------------ */
/* Shortcuts tab (click-to-capture)                                    */
/* ------------------------------------------------------------------ */

static const char *keyval_to_token(guint keyval, char single_buf[2])
{
    if (keyval >= 'a' && keyval <= 'z') {
        single_buf[0] = (char)toupper((unsigned char)keyval);
        single_buf[1] = '\0';
        return single_buf;
    }
    if (keyval >= 'A' && keyval <= 'Z') {
        single_buf[0] = (char)keyval;
        single_buf[1] = '\0';
        return single_buf;
    }
    if (keyval >= '0' && keyval <= '9') {
        single_buf[0] = (char)keyval;
        single_buf[1] = '\0';
        return single_buf;
    }
    switch (keyval) {
    case GDK_KEY_BackSpace:    return "BackSpace";
    case GDK_KEY_Delete:       return "Delete";
    case GDK_KEY_Insert:       return "Insert";
    case GDK_KEY_Home:         return "Home";
    case GDK_KEY_End:          return "End";
    case GDK_KEY_Page_Up:      return "Page_Up";
    case GDK_KEY_Page_Down:    return "Page_Down";
    case GDK_KEY_Up:           return "Up";
    case GDK_KEY_Down:         return "Down";
    case GDK_KEY_Left:         return "Left";
    case GDK_KEY_Right:        return "Right";
    case GDK_KEY_Return:       return "Return";
    case GDK_KEY_Tab:          return "Tab";
    case GDK_KEY_space:        return "space";
    case GDK_KEY_plus:         return "plus";
    case GDK_KEY_minus:        return "minus";
    case GDK_KEY_equal:        return "equal";
    case GDK_KEY_comma:        return "comma";
    case GDK_KEY_period:       return "period";
    case GDK_KEY_slash:        return "slash";
    case GDK_KEY_backslash:    return "backslash";
    case GDK_KEY_bracketleft:  return "bracketleft";
    case GDK_KEY_bracketright: return "bracketright";
    case GDK_KEY_apostrophe:   return "apostrophe";
    case GDK_KEY_grave:        return "grave";
    case GDK_KEY_semicolon:    return "semicolon";
    case GDK_KEY_F1:           return "f1";
    case GDK_KEY_F2:           return "f2";
    case GDK_KEY_F3:           return "f3";
    case GDK_KEY_F4:           return "f4";
    case GDK_KEY_F5:           return "f5";
    case GDK_KEY_F6:           return "f6";
    case GDK_KEY_F7:           return "f7";
    case GDK_KEY_F8:           return "f8";
    case GDK_KEY_F9:           return "f9";
    case GDK_KEY_F10:          return "f10";
    case GDK_KEY_F11:          return "f11";
    case GDK_KEY_F12:          return "f12";
    default:                   return NULL;
    }
}

static void on_hotkey_clicked(GtkButton *btn, gpointer data)
{
    PFSettingsState *st = data;
    int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "pf-hk-idx"));
    if (st->capturing_index >= 0 && st->capturing_index < PF_HOTKEY_COUNT) {
        gtk_button_set_label(GTK_BUTTON(st->hotkey_buttons[st->capturing_index]),
                             st->capture_prev);
    }
    st->capturing_index = idx;
    const char *cur = gtk_button_get_label(btn);
    g_strlcpy(st->capture_prev, cur ? cur : pf_hotkeys[idx].default_accel,
              sizeof(st->capture_prev));
    gtk_button_set_label(btn, pf_tr("Press a key..."));
    gtk_widget_grab_focus(GTK_WIDGET(btn));

    char *msg = g_strdup_printf(
        pf_tr("Press a key combination for %s. Esc cancels."),
        pf_tr(pf_hotkeys[idx].label));
    gtk_label_set_text(GTK_LABEL(st->hotkey_status), msg);
    g_free(msg);
}

static gboolean on_hotkey_key_press(GtkWidget *widget, GdkEventKey *event,
                                    gpointer data)
{
    (void)widget;
    PFSettingsState *st = data;
    if (st->capturing_index < 0 || st->capturing_index >= PF_HOTKEY_COUNT)
        return FALSE;

    bool ctrl  = (event->state & GDK_CONTROL_MASK) != 0;
    bool shift = (event->state & GDK_SHIFT_MASK) != 0;
    bool alt   = (event->state & GDK_MOD1_MASK) != 0;
    bool super = (event->state & GDK_SUPER_MASK) != 0;

    if (event->keyval == GDK_KEY_Escape && !ctrl && !shift && !alt && !super) {
        gtk_button_set_label(GTK_BUTTON(st->hotkey_buttons[st->capturing_index]),
                             st->capture_prev);
        st->capturing_index = -1;
        gtk_label_set_text(GTK_LABEL(st->hotkey_status),
                           pf_tr("Shortcut capture cancelled."));
        return TRUE;
    }

    /* Ignore bare modifier key presses. */
    if (event->keyval >= GDK_KEY_Shift_L && event->keyval <= GDK_KEY_Hyper_R)
        return TRUE;

    if (!ctrl && !shift && !alt && !super) {
        gtk_label_set_text(GTK_LABEL(st->hotkey_status),
                           pf_tr("Hold Ctrl, Shift or Alt and press a key."));
        return TRUE;
    }

    char single[2] = {0, 0};
    const char *token = keyval_to_token(event->keyval, single);
    if (!token) {
        gtk_label_set_text(GTK_LABEL(st->hotkey_status),
                           pf_tr("That key is not supported for shortcuts."));
        return TRUE;
    }

    char accel[64] = {0};
    if (ctrl)  g_strlcat(accel, "Ctrl+", sizeof(accel));
    if (shift) g_strlcat(accel, "Shift+", sizeof(accel));
    if (alt)   g_strlcat(accel, "Alt+", sizeof(accel));
    if (super) g_strlcat(accel, "Super+", sizeof(accel));
    g_strlcat(accel, token, sizeof(accel));

    if (!pf_hotkey_valid(accel)) {
        char *msg = g_strdup_printf(pf_tr("Invalid shortcut: %s"), accel);
        gtk_label_set_text(GTK_LABEL(st->hotkey_status), msg);
        g_free(msg);
        return TRUE;
    }

    gtk_button_set_label(GTK_BUTTON(st->hotkey_buttons[st->capturing_index]),
                         accel);
    char *msg = g_strdup_printf(pf_tr("Shortcut set: %s"), accel);
    gtk_label_set_text(GTK_LABEL(st->hotkey_status), msg);
    g_free(msg);
    st->capturing_index = -1;
    return TRUE;
}

static bool validate_and_collect_hotkeys(PFSettingsState *st)
{
    if (st->capturing_index >= 0 && st->capturing_index < PF_HOTKEY_COUNT) {
        gtk_button_set_label(GTK_BUTTON(st->hotkey_buttons[st->capturing_index]),
                             st->capture_prev);
        st->capturing_index = -1;
    }

    char seen[PF_HOTKEY_COUNT][64];
    int seen_count = 0;
    char encoded[1024] = {0};

    for (int i = 0; i < PF_HOTKEY_COUNT; i++) {
        const char *label = gtk_button_get_label(GTK_BUTTON(st->hotkey_buttons[i]));
        if (!label || !*label)
            continue;
        if (!pf_hotkey_valid(label)) {
            char *msg = g_strdup_printf(pf_tr("Invalid shortcut: %s"), label);
            pf_ui_error(st->app, pf_tr("Settings"), msg);
            g_free(msg);
            return false;
        }
        for (int k = 0; k < seen_count; k++) {
            if (g_ascii_strcasecmp(seen[k], label) == 0) {
                char *msg = g_strdup_printf(
                    pf_tr("Shortcut is used more than once: %s"), label);
                pf_ui_error(st->app, pf_tr("Settings"), msg);
                g_free(msg);
                return false;
            }
        }
        g_strlcpy(seen[seen_count++], label, sizeof(seen[0]));
        if (encoded[0])
            g_strlcat(encoded, ";", sizeof(encoded));
        g_strlcat(encoded, pf_hotkeys[i].action, sizeof(encoded));
        g_strlcat(encoded, "=", sizeof(encoded));
        g_strlcat(encoded, label, sizeof(encoded));
    }

    g_strlcpy(st->draft.hotkeys, encoded, sizeof(st->draft.hotkeys));
    return true;
}

static GtkWidget *build_shortcuts_page(PFSettingsState *st)
{
    GtkWidget *grid = new_page_grid();
    int row = 0;

    add_section(grid, &row, "APPLICATION SHORTCUTS");
    for (int i = 0; i < PF_HOTKEY_COUNT; i++) {
        const char *saved = pf_hotkey_lookup(st->draft.hotkeys,
                                             pf_hotkeys[i].action);
        const char *val = (saved && *saved) ? saved : pf_hotkeys[i].default_accel;
        GtkWidget *btn = gtk_button_new_with_label(val);
        g_object_set_data(G_OBJECT(btn), "pf-hk-idx", GINT_TO_POINTER(i));
        g_signal_connect(btn, "clicked", G_CALLBACK(on_hotkey_clicked), st);
        g_signal_connect(btn, "key-press-event",
                         G_CALLBACK(on_hotkey_key_press), st);
        st->hotkey_buttons[i] = btn;
        add_labeled_row(grid, &row, pf_hotkeys[i].label, btn);
    }

    st->hotkey_status = gtk_label_new(
        pf_tr("Click a shortcut, then press the new key combination."));
    gtk_label_set_xalign(GTK_LABEL(st->hotkey_status), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(st->hotkey_status), TRUE);
    add_full_row(grid, &row, st->hotkey_status);

    GtkWidget *fixed_hint = gtk_label_new(
        pf_tr("Tool keys B/E/G/I/S/W, symmetry H/V and brush digits 1-8 are fixed."));
    gtk_label_set_xalign(GTK_LABEL(fixed_hint), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(fixed_hint), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(fixed_hint),
                                "pf-welcome-hint");
    add_full_row(grid, &row, fixed_hint);

    return wrap_scrolled(grid);
}

/* ------------------------------------------------------------------ */
/* Restore defaults & dialog lifecycle                                 */
/* ------------------------------------------------------------------ */

static void on_restore_defaults(GtkButton *btn, gpointer data)
{
    (void)btn;
    PFSettingsState *st = data;
    PFConfig def;
    pf_config_defaults(&def);

    /* Preserve current language and custom palettes just like the old window. */
    g_strlcpy(def.language, st->draft.language, sizeof(def.language));
    g_strlcpy(def.custom_palettes, st->draft.custom_palettes,
              sizeof(def.custom_palettes));
    st->draft = def;

    st->lock_signals = true;
    gtk_combo_box_set_active(GTK_COMBO_BOX(st->grid_combo), 1); /* 32 x 32 */
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->brush_spin), def.default_brush);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->zoom_spin), def.zoom);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(st->grid_check), def.show_grid);
    gtk_entry_set_text(GTK_ENTRY(st->checker_light_entry), def.checker_light);
    gtk_entry_set_text(GTK_ENTRY(st->checker_dark_entry), def.checker_dark);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->win_w_spin), def.window_width);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(st->win_h_spin), def.window_height);
    for (int i = 0; i < PF_HOTKEY_COUNT; i++) {
        gtk_button_set_label(GTK_BUTTON(st->hotkey_buttons[i]),
                             pf_hotkeys[i].default_accel);
    }
    st->capturing_index = -1;
    st->lock_signals = false;

    fill_palette_book_combo(st, def.palette_book);
    gtk_widget_queue_draw(st->palette_preview);
    gtk_widget_queue_draw(st->checker_preview);
}

void pf_settings_open(PFApp *app)
{
    if (!app || !app->window)
        return;

    PFSettingsState st;
    memset(&st, 0, sizeof(st));
    st.app = app;
    st.draft = app->config;
    st.editing_index = -1;
    st.capturing_index = -1;
    parse_custom_entries(st.draft.custom_palettes, &st);

    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        pf_tr("PXelementa Settings"), GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        pf_tr("Cancel"), GTK_RESPONSE_CANCEL,
        pf_tr("Save"), GTK_RESPONSE_ACCEPT,
        NULL);
    st.dialog = dialog;
    gtk_window_set_default_size(GTK_WINDOW(dialog), 640, 680);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);

    GtkWidget *restore_btn = gtk_button_new_with_label(pf_tr("Restore defaults"));
    g_signal_connect(restore_btn, "clicked", G_CALLBACK(on_restore_defaults), &st);
    GtkWidget *action_area = gtk_dialog_get_action_area(GTK_DIALOG(dialog));
    gtk_box_pack_start(GTK_BOX(action_area), restore_btn, FALSE, FALSE, 0);
    gtk_button_box_set_child_secondary(GTK_BUTTON_BOX(action_area),
                                       restore_btn, TRUE);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_general_page(&st),
                             gtk_label_new(pf_tr("General")));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_palettes_page(&st),
                             gtk_label_new(pf_tr("Palettes")));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_shortcuts_page(&st),
                             gtk_label_new(pf_tr("Shortcuts")));

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_pack_start(GTK_BOX(content), notebook, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);

    for (;;) {
        gint response = gtk_dialog_run(GTK_DIALOG(dialog));
        if (response != GTK_RESPONSE_ACCEPT)
            break;
        if (!validate_and_collect_hotkeys(&st))
            continue;

        encode_custom_entries(&st, st.draft.custom_palettes,
                              sizeof(st.draft.custom_palettes));
        pf_palette_set_custom(st.draft.custom_palettes);
        pf_config_clamp(&st.draft);
        app->config = st.draft;
        pf_config_save(&app->config);
        pf_app_apply_config(app);
        pf_ui_update_status(app, pf_tr("Settings saved"));
        break;
    }

    gtk_widget_destroy(dialog);
}
