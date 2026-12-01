/*
 * PXelementa - widget construction and UI refresh helpers.
 * Internal interface between app.c and ui.c.
 */
#ifndef PF_UI_H
#define PF_UI_H

#include <gtk/gtk.h>
#include <stdbool.h>

#include "pf_config.h"
#include "pf_document.h"
#include "pf_image.h"

typedef struct PFApp PFApp;

void pf_ui_build(PFApp *app);

void pf_ui_update_actions(PFApp *app);
void pf_ui_update_zoom(PFApp *app);
void pf_ui_update_status(PFApp *app, const char *text);
void pf_ui_update_cursor(PFApp *app, int x, int y, bool valid);
void pf_ui_retranslate(PFApp *app);
void pf_ui_refresh_palette(PFApp *app);
void pf_ui_refresh_color(PFApp *app);
void pf_ui_update_tab(PFDocument *doc);
void pf_ui_attach_document(PFApp *app, PFDocument *doc);
void pf_ui_show_welcome(PFApp *app);
void pf_ui_remove_welcome(PFApp *app);

void pf_ui_new_dialog(PFApp *app);
void pf_ui_noise_dialog(PFApp *app);
void pf_ui_fill_selection_dialog(PFApp *app);
void pf_ui_show_canvas_menu(PFApp *app, GdkEventButton *event);
void pf_ui_open_dialog(PFApp *app);
bool pf_ui_save_dialog(PFApp *app, PFDocument *doc);     /* Save or Save As */
bool pf_ui_save_as_dialog(PFApp *app, PFDocument *doc);  /* Always ask for a path */
bool pf_ui_export_dialog(PFApp *app, PFDocument *doc);   /* Export as PNG */
bool pf_ui_prompt_discard(PFApp *app, PFDocument *doc);  /* Save/Discard/Cancel */

void pf_ui_error(PFApp *app, const char *title, const char *message);
void pf_ui_info(PFApp *app, const char *title, const char *message);

#endif /* PF_UI_H */
