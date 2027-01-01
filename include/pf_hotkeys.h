/*
 * PXelementa - configurable application shortcuts.
 *
 * Shortcuts are stored as a compact string in the shared JSON settings:
 *   new=Ctrl+N;open=Ctrl+O;save=Ctrl+S;...
 *
 * The editor converts each entry to a GTK accelerator, and the native
 * GTK3 settings dialog edits and validates the same string.
 */
#ifndef PF_HOTKEYS_H
#define PF_HOTKEYS_H

#include <stdbool.h>
#include <stddef.h>

#define PF_HOTKEY_COUNT 17

typedef struct {
    const char *action;        /* stable key used in the settings file */
    const char *label;         /* English label (translation key) */
    const char *default_accel; /* human readable, e.g. "Ctrl+Shift+Z" */
} PFHotkeyDef;

extern const PFHotkeyDef pf_hotkeys[PF_HOTKEY_COUNT];

/* Encoded defaults, e.g. "new=Ctrl+N;open=Ctrl+O;...". */
void pf_hotkeys_defaults(char *out, size_t cap);

/* Look up one action in an encoded string.  Returns a pointer to a
 * static buffer, or "" when the action is missing/disabled. */
const char *pf_hotkey_lookup(const char *encoded, const char *action);

/* Validate a human readable accelerator ("Ctrl+Shift+Z"). */
bool pf_hotkey_valid(const char *accel);

/* Convert "Ctrl+Shift+Z" to a GTK accelerator ("<Primary><Shift>z"). */
bool pf_hotkey_to_gtk(const char *accel, char *out, size_t cap);

#endif /* PF_HOTKEYS_H */
