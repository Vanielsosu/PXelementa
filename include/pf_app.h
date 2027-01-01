/*
 * PXelementa - application state and shared actions.
 */
#ifndef PF_APP_H
#define PF_APP_H

#include <gtk/gtk.h>
#include <stdbool.h>
#include <sys/types.h>

#include "pf_config.h"
#include "pf_image.h"

typedef struct PFDocument PFDocument;

typedef enum {
    PF_TOOL_PENCIL = 0,
    PF_TOOL_ERASER,
    PF_TOOL_FILL,
    PF_TOOL_PICKER,
    PF_TOOL_SELECT,
    PF_TOOL_WAND,
    PF_TOOL_COUNT
} PFTool;

typedef struct PFApp {
    GtkApplication *application;
    GtkWidget *window;
    GtkWidget *header_bar;
    GtkWidget *notebook;
    GtkWidget *status_label;
    GtkWidget *coords_label;
    GtkWidget *zoom_label;
    GtkWidget *grid_toggle;
    GtkWidget *palette_combo;
    GtkWidget *palette_view;
    GtkWidget *color_view;
    GtkWidget *color_hex_label;
    GtkWidget *color_button;
    GtkWidget *brush_spin;
    GtkWidget *tool_buttons[PF_TOOL_COUNT];
    GtkWidget *section_symmetry;
    GtkWidget *sym_h_button;
    GtkWidget *sym_v_button;
    GtkWidget *welcome_page;
    GtkWidget *undo_button;
    GtkWidget *redo_button;
    GtkWidget *settings_button;
    GtkWidget *save_button;
    GtkWidget *export_button;
    GtkWidget *zoom_in_button;
    GtkWidget *zoom_out_button;
    GtkWidget *subtitle_label;
    GtkWidget *label_new;
    GtkWidget *label_open;
    GtkWidget *label_save;
    GtkWidget *label_export;
    GtkWidget *label_settings;
    GtkWidget *section_tools;
    GtkWidget *label_brush;
    GtkWidget *section_colour;
    GtkWidget *section_palette;
    GtkWidget *section_shortcuts;
    GtkWidget *welcome_subtitle;
    GtkWidget *welcome_create;
    GtkWidget *welcome_custom;
    GtkWidget *welcome_or;
    GtkWidget *welcome_open;
    GtkWidget *shortcut_label;
    GtkWidget *menu_button;

    PFConfig config;
    PFDocument *active;
    PFColor primary;
    PFColor secondary;
    int brush_size;
    PFTool tool;
    unsigned int symmetry_mode;
    int zoom;
    bool show_grid;

    gboolean quitting;
} PFApp;

extern PFApp *pf_app;

PFApp *pf_app_create(void);
void pf_app_startup_ui(PFApp *app, GtkApplication *gtk_app);
void pf_app_free(PFApp *app);

void pf_app_set_active(PFApp *app, PFDocument *doc);
void pf_app_set_tool(PFApp *app, PFTool tool);
void pf_app_toggle_symmetry(PFApp *app, unsigned int flag);
void pf_app_zoom_step(PFApp *app, int direction);
void pf_app_set_zoom(PFApp *app, int zoom);
void pf_app_toggle_grid(PFApp *app);
void pf_app_select_all(PFApp *app);
void pf_app_clear_selection(PFApp *app);
void pf_app_fill_selection(PFApp *app);
void pf_app_fill_selection_with_color(PFApp *app, PFColor color);
void pf_app_crop_selection(PFApp *app);
void pf_app_smart_select(PFApp *app, int x, int y);
void pf_app_generate_noise(PFApp *app);
void pf_app_set_palette_book(PFApp *app, const char *name);
void pf_app_select_color(PFApp *app, PFColor color);
void pf_app_pick_color(PFApp *app, PFColor color, bool from_canvas);
void pf_app_update_actions(PFApp *app);
void pf_app_notify_modified(PFApp *app);

void pf_app_new_document(PFApp *app, int w, int h);
void pf_app_open_path(PFApp *app, const char *path);
void pf_app_import_image(PFApp *app, const char *path);
void pf_app_open_any(PFApp *app, const char *path);
void pf_app_close_document(PFApp *app, PFDocument *doc);
bool pf_app_save_active(PFApp *app, bool force_dialog);
bool pf_app_export_active(PFApp *app);
void pf_app_quit(PFApp *app);

void pf_app_reload_config(PFApp *app);
void pf_app_apply_config(PFApp *app);
void pf_app_open_settings(PFApp *app);

#endif /* PF_APP_H */
