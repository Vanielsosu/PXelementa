/*
 * PXelementa - native GTK3 preferences dialog.
 *
 * Replaces the external C#/.NET GtkSharp settings window with an integrated
 * in-process dialog covering General, Palettes and Shortcuts preferences.
 */
#ifndef PF_SETTINGS_H
#define PF_SETTINGS_H

typedef struct PFApp PFApp;

/* Open the modal preferences dialog and apply changes live on Save. */
void pf_settings_open(PFApp *app);

#endif /* PF_SETTINGS_H */
