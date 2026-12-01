/*
 * PXelementa - entry point.
 */
#include <gtk/gtk.h>

#include "pf_app.h"
#include "pf_config.h"
#include "pf_ui.h"

static int g_new_size = 0;
static char *g_open_path = NULL;

static GOptionEntry option_entries[] = {
    {"new", 'n', 0, G_OPTION_ARG_INT, &g_new_size,
     "Create a new SIZE x SIZE canvas (16, 32 or 64)", "SIZE"},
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
        pf_app_open_path(app, g_open_path);
    } else if (g_new_size == 16 || g_new_size == 32 || g_new_size == 64) {
        pf_app_new_document(app, g_new_size, g_new_size);
    } else if (g_new_size != 0) {
        pf_ui_error(app, "Invalid canvas size",
                    "Use --new 16, --new 32 or --new 64.");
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
    g_free(g_open_path);
    return status;
}
