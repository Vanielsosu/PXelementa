#define _DEFAULT_SOURCE

#include "pf_hotkeys.h"

#include <glib.h>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

const PFHotkeyDef pf_hotkeys[PF_HOTKEY_COUNT] = {
    {"new", "New project", "Ctrl+N"},
    {"open", "Open project", "Ctrl+O"},
    {"save", "Save", "Ctrl+S"},
    {"save-as", "Save as", "Ctrl+Shift+S"},
    {"export", "Export PNG", "Ctrl+E"},
    {"undo", "Undo", "Ctrl+Z"},
    {"redo", "Redo", "Ctrl+Shift+Z"},
    {"zoom-in", "Zoom in", "Ctrl+plus"},
    {"zoom-out", "Zoom out", "Ctrl+minus"},
    {"select-all", "Select all", "Ctrl+A"},
    {"select-none", "Cancel selection", "Ctrl+Shift+A"},
    {"fill-selection", "Fill selection", "Ctrl+BackSpace"},
    {"crop", "Crop to selection", "Ctrl+Shift+X"},
    {"noise", "Generate noise", "Ctrl+Shift+N"},
    {"settings", "Settings", "Ctrl+comma"},
    {"close-tab", "Close tab", "Ctrl+W"},
    {"quit", "Quit", "Ctrl+Q"},
};

static const char *const modifier_names[] = {
    "ctrl", "control", "primary", "shift", "alt", "super",
};

static const char *const key_names[] = {
    "backspace", "delete", "insert", "home", "end", "page_up", "page_down",
    "up", "down", "left", "right", "space", "return", "escape", "tab",
    "plus", "minus", "equal", "comma", "period", "slash", "backslash",
    "bracketleft", "bracketright", "apostrophe", "grave", "semicolon",
    "f1", "f2", "f3", "f4", "f5", "f6", "f7", "f8", "f9", "f10", "f11",
    "f12",
};

static bool is_key_token(const char *token) {
    if (!token || !*token) {
        return false;
    }
    if (token[1] == '\0') {
        unsigned char c = (unsigned char)token[0];
        return isalnum(c) != 0;
    }
    for (size_t i = 0; i < sizeof(key_names) / sizeof(key_names[0]); i++) {
        if (g_ascii_strcasecmp(token, key_names[i]) == 0) {
            return true;
        }
    }
    return false;
}

static bool is_modifier(const char *token) {
    for (size_t i = 0; i < sizeof(modifier_names) / sizeof(modifier_names[0]); i++) {
        if (g_ascii_strcasecmp(token, modifier_names[i]) == 0) {
            return true;
        }
    }
    return false;
}

void pf_hotkeys_defaults(char *out, size_t cap) {
    if (!out || cap == 0) {
        return;
    }
    out[0] = '\0';
    for (int i = 0; i < PF_HOTKEY_COUNT; i++) {
        if (i > 0) {
            g_strlcat(out, ";", cap);
        }
        g_strlcat(out, pf_hotkeys[i].action, cap);
        g_strlcat(out, "=", cap);
        g_strlcat(out, pf_hotkeys[i].default_accel, cap);
    }
}

const char *pf_hotkey_lookup(const char *encoded, const char *action) {
    static char value[64];
    value[0] = '\0';
    if (!encoded || !action) {
        return value;
    }
    size_t action_len = strlen(action);
    const char *p = encoded;
    while (*p) {
        const char *end = strchr(p, ';');
        if (!end) {
            end = p + strlen(p);
        }
        const char *eq = memchr(p, '=', (size_t)(end - p));
        if (eq && (size_t)(eq - p) == action_len &&
            strncmp(p, action, action_len) == 0) {
            size_t n = (size_t)(end - eq - 1);
            if (n >= sizeof(value)) {
                n = sizeof(value) - 1;
            }
            memcpy(value, eq + 1, n);
            value[n] = '\0';
            return value;
        }
        p = *end ? end + 1 : end;
    }
    return value;
}

bool pf_hotkey_valid(const char *accel) {
    if (!accel || !*accel) {
        return false;
    }
    char copy[96];
    snprintf(copy, sizeof(copy), "%s", accel);
    bool has_modifier = false;
    char *save = NULL;
    char *token = strtok_r(copy, "+", &save);
    char *last = NULL;
    while (token) {
        while (*token == ' ') {
            token++;
        }
        if (!*token) {
            return false;
        }
        if (is_modifier(token)) {
            has_modifier = true;
        } else {
            if (last) {
                return false;
            }
            last = token;
        }
        token = strtok_r(NULL, "+", &save);
    }
    return has_modifier && last && is_key_token(last);
}

bool pf_hotkey_to_gtk(const char *accel, char *out, size_t cap) {
    if (!out || cap == 0) {
        return false;
    }
    out[0] = '\0';
    if (!pf_hotkey_valid(accel)) {
        return false;
    }
    char copy[96];
    snprintf(copy, sizeof(copy), "%s", accel);
    char *save = NULL;
    char *token = strtok_r(copy, "+", &save);
    const char *key = NULL;
    while (token) {
        while (*token == ' ') {
            token++;
        }
        if (is_modifier(token)) {
            if (g_ascii_strcasecmp(token, "ctrl") == 0 ||
                g_ascii_strcasecmp(token, "control") == 0 ||
                g_ascii_strcasecmp(token, "primary") == 0) {
                g_strlcat(out, "<Primary>", cap);
            } else if (g_ascii_strcasecmp(token, "shift") == 0) {
                g_strlcat(out, "<Shift>", cap);
            } else if (g_ascii_strcasecmp(token, "alt") == 0) {
                g_strlcat(out, "<Alt>", cap);
            } else {
                g_strlcat(out, "<Super>", cap);
            }
        } else {
            key = token;
        }
        token = strtok_r(NULL, "+", &save);
    }
    if (!key) {
        return false;
    }
    if (strlen(key) == 1) {
        char lower = (char)tolower((unsigned char)key[0]);
        g_strlcat(out, (char[]){lower, '\0'}, cap);
    } else {
        g_strlcat(out, key, cap);
    }
    return true;
}
