/*
 * PXelementa - entry point.
 */
#include <gtk/gtk.h>

#include "pf_app.h"
#include "pf_config.h"
#include "pf_symmetry.h"
#include "pf_ui.h"

static char *g_new_spec = NULL;
static char *g_open_path = NULL;

static GOptionEntry option_entries[] = {
    {"new", 'n', 0, G_OPTION_ARG_STRING, &g_new_spec,
     "Create a new canvas (SIZE or WIDTHxHEIGHT, 1..4096)", "SIZE"},
    {"open", 'o', 0, G_OPTION_ARG_FILENAME, &g_open_path,
     "Open a TGA project on startup", "FILE"},
    {NULL, 0, 0, 0, NULL, NULL, NULL},
};

static void on_activate(GtkApplication *gtk_app, gpointer data)
{
    (void)data;
    PFApp *app = pf_app_create();
    pf_app_startup_ui(app, gtk_app);
    if (g_open_path && *g_open_path) {
        pf_app_open_any(app, g_open_path);
    } else if (g_new_spec && *g_new_spec) {
        int w = 0, h = 0;
        if (pf_parse_canvas_spec(g_new_spec, &w, &h)) {
            pf_app_new_document(app, w, h);
        } else {
            pf_ui_error(app, "Invalid canvas size",
                        "Use --new SIZE or --new WIDTHxHEIGHT (1..4096), "
                        "for example --new 32 or --new 128x96.");
        }
    }
}

int main(int argc, char **argv)
{
    GtkApplication *gtk_app = gtk_application_new(
        "org.pxelementa.Editor", G_APPLICATION_NON_UNIQUE);
    g_application_add_main_option_entries(G_APPLICATION(gtk_app), option_entries);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(on_activate), NULL);

    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    if (pf_app)
        pf_app_free(pf_app);
    g_object_unref(gtk_app);
    g_free(g_new_spec);
    g_free(g_open_path);
    return status;
}
