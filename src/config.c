#include "pf_config.h"

#include "pf_image.h"
#include "pf_hotkeys.h"
#include "pf_i18n.h"
#include "pf_palette.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

static char g_config_path[2048];
static char g_config_dir[1024];
static char g_output_dir[1024];
static int g_paths_ready = 0;

static void derive_paths(void) {
    if (g_paths_ready) {
        return;
    }
    g_paths_ready = 1;

    const char *override_path = getenv("PXELEMENTA_CONFIG");
    if (override_path && *override_path) {
        snprintf(g_config_path, sizeof(g_config_path), "%s", override_path);
        snprintf(g_config_dir, sizeof(g_config_dir), "%s", override_path);
        char *slash = strrchr(g_config_dir, '/');
        if (slash && slash != g_config_dir) {
            *slash = '\0';
        } else {
            snprintf(g_config_dir, sizeof(g_config_dir), ".");
        }
        return;
    }

    const char *xdg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (xdg && *xdg) {
        snprintf(g_config_dir, sizeof(g_config_dir), "%s/pxelem", xdg);
    } else if (home && *home) {
        snprintf(g_config_dir, sizeof(g_config_dir), "%s/.config/pxelem", home);
    } else {
        snprintf(g_config_dir, sizeof(g_config_dir), ".pxelem");
    }
    snprintf(g_config_path, sizeof(g_config_path), "%s/settings.json", g_config_dir);
}

const char *pf_config_dir(void) {
    derive_paths();
    return g_config_dir;
}

const char *pf_config_path(void) {
    derive_paths();
    return g_config_path;
}

static void derive_output_dir(void) {
    if (g_output_dir[0]) {
        return;
    }
    const char *override_dir = getenv("PXELEMENTA_OUTPUT_DIR");
    const char *home = getenv("HOME");
    if (override_dir && *override_dir) {
        snprintf(g_output_dir, sizeof(g_output_dir), "%s", override_dir);
    } else if (home && *home) {
        snprintf(g_output_dir, sizeof(g_output_dir), "%s/Documents/pxelem", home);
    } else {
        snprintf(g_output_dir, sizeof(g_output_dir), "pxelem-output");
    }
}

const char *pf_output_dir(void) {
    derive_output_dir();
    return g_output_dir;
}

static int mkdir_p(const char *path);

bool pf_output_dir_ensure(void) {
    derive_output_dir();
    return mkdir_p(g_output_dir) == 0;
}

void pf_config_defaults(PFConfig *cfg) {
    if (!cfg) {
        return;
    }
    memset(cfg, 0, sizeof(*cfg));
    cfg->default_grid = 32;
    cfg->default_brush = 1;
    cfg->zoom = 8;
    cfg->show_grid = true;
    snprintf(cfg->palette_book, sizeof(cfg->palette_book), "PICO-8");
    snprintf(cfg->checker_light, sizeof(cfg->checker_light), "#3A3A40");
    snprintf(cfg->checker_dark, sizeof(cfg->checker_dark), "#242429");
    cfg->window_width = 1180;
    cfg->window_height = 760;
    snprintf(cfg->language, sizeof(cfg->language), "en");
    pf_hotkeys_defaults(cfg->hotkeys, sizeof(cfg->hotkeys));
}

void pf_config_clamp(PFConfig *cfg) {
    if (!cfg) {
        return;
    }
    if (cfg->default_grid != 16 && cfg->default_grid != 32 && cfg->default_grid != 64) {
        cfg->default_grid = 32;
    }
    if (cfg->default_brush < 1) {
        cfg->default_brush = 1;
    }
    if (cfg->default_brush > 8) {
        cfg->default_brush = 8;
    }
    if (cfg->zoom < 1) {
        cfg->zoom = 1;
    }
    if (cfg->zoom > 32) {
        cfg->zoom = 32;
    }
    if (!pf_palette_book_name_valid(cfg->palette_book)) {
        snprintf(cfg->palette_book, sizeof(cfg->palette_book), "PICO-8");
    }
    bool ok = false;
    pf_color_from_hex(cfg->checker_light, &ok);
    if (!ok) {
        snprintf(cfg->checker_light, sizeof(cfg->checker_light), "#3A3A40");
    }
    pf_color_from_hex(cfg->checker_dark, &ok);
    if (!ok) {
        snprintf(cfg->checker_dark, sizeof(cfg->checker_dark), "#242429");
    }
    if (cfg->window_width < 800) {
        cfg->window_width = 800;
    }
    if (cfg->window_width > 3840) {
        cfg->window_width = 3840;
    }
    if (cfg->window_height < 560) {
        cfg->window_height = 560;
    }
    if (cfg->window_height > 2160) {
        cfg->window_height = 2160;
    }
    if (!pf_language_valid(cfg->language)) {
        snprintf(cfg->language, sizeof(cfg->language), "en");
    }
    if (strlen(cfg->custom_palettes) >= sizeof(cfg->custom_palettes)) {
        cfg->custom_palettes[0] = '\0';
    }
    if (strlen(cfg->hotkeys) >= sizeof(cfg->hotkeys)) {
        pf_hotkeys_defaults(cfg->hotkeys, sizeof(cfg->hotkeys));
    }
}

/* ------------------------------------------------------------------ */
/* Tiny flat-JSON reader.  The settings schema is intentionally flat,  */
/* so this keeps the C side dependency-free.                          */
/* ------------------------------------------------------------------ */

static void skip_ws(const char **p) {
    while (**p == ' ' || **p == '\t' || **p == '\n' || **p == '\r') {
        (*p)++;
    }
}

static int parse_string(const char **p, char *out, size_t cap) {
    skip_ws(p);
    if (**p != '"') {
        return 0;
    }
    (*p)++;
    size_t n = 0;
    while (**p && **p != '"') {
        char c = **p;
        if (c == '\\') {
            (*p)++;
            c = **p;
            switch (c) {
            case 'n':
                c = '\n';
                break;
            case 't':
                c = '\t';
                break;
            case 'r':
                c = '\r';
                break;
            case '"':
            case '\\':
            case '/':
                break;
            case 'u': {
                unsigned value = 0;
                for (int i = 0; i < 4; i++) {
                    (*p)++;
                    char hex = **p;
                    value <<= 4;
                    if (hex >= '0' && hex <= '9') {
                        value |= (unsigned)(hex - '0');
                    } else if (hex >= 'a' && hex <= 'f') {
                        value |= (unsigned)(hex - 'a' + 10);
                    } else if (hex >= 'A' && hex <= 'F') {
                        value |= (unsigned)(hex - 'A' + 10);
                    }
                }
                c = value < 128 ? (char)value : '?';
                break;
            }
            default:
                break;
            }
        }
        if (n + 1 < cap) {
            out[n++] = c;
        }
        (*p)++;
    }
    if (**p != '"') {
        return 0;
    }
    (*p)++;
    if (cap) {
        out[n] = '\0';
    }
    return 1;
}

static void apply_int(PFConfig *cfg, const char *key, long value) {
    if (strcmp(key, "default_grid") == 0) {
        cfg->default_grid = (int)value;
    } else if (strcmp(key, "default_brush") == 0) {
        cfg->default_brush = (int)value;
    } else if (strcmp(key, "zoom") == 0) {
        cfg->zoom = (int)value;
    } else if (strcmp(key, "window_width") == 0) {
        cfg->window_width = (int)value;
    } else if (strcmp(key, "window_height") == 0) {
        cfg->window_height = (int)value;
    } else if (strcmp(key, "show_grid") == 0) {
        cfg->show_grid = value != 0;
    }
}

static void copy_checked(char *dest, size_t size, const char *value) {
    size_t length = strlen(value);
    if (length < size) {
        memcpy(dest, value, length + 1);
    }
}

static void apply_string(PFConfig *cfg, const char *key, const char *value) {
    if (strcmp(key, "palette_book") == 0) {
        copy_checked(cfg->palette_book, sizeof(cfg->palette_book), value);
    } else if (strcmp(key, "checker_light") == 0) {
        bool ok = false;
        pf_color_from_hex(value, &ok);
        if (ok) {
            copy_checked(cfg->checker_light, sizeof(cfg->checker_light), value);
        }
    } else if (strcmp(key, "checker_dark") == 0) {
        bool ok = false;
        pf_color_from_hex(value, &ok);
        if (ok) {
            copy_checked(cfg->checker_dark, sizeof(cfg->checker_dark), value);
        }
    } else if (strcmp(key, "language") == 0) {
        copy_checked(cfg->language, sizeof(cfg->language), value);
    } else if (strcmp(key, "hotkeys") == 0) {
        copy_checked(cfg->hotkeys, sizeof(cfg->hotkeys), value);
    } else if (strcmp(key, "custom_palettes") == 0) {
        copy_checked(cfg->custom_palettes, sizeof(cfg->custom_palettes), value);
    }
}

static int parse_document(PFConfig *cfg, char *buf) {
    const char *p = buf;
    skip_ws(&p);
    if (*p != '{') {
        return 0;
    }
    p++;
    for (;;) {
        skip_ws(&p);
        if (*p == '}') {
            return 1;
        }
        if (*p == '\0') {
            return 0;
        }
        char key[128];
        if (!parse_string(&p, key, sizeof(key))) {
            return 0;
        }
        skip_ws(&p);
        if (*p != ':') {
            return 0;
        }
        p++;
        skip_ws(&p);
        if (*p == '"') {
            char value[2048];
            if (!parse_string(&p, value, sizeof(value))) {
                return 0;
            }
            apply_string(cfg, key, value);
        } else if (*p == 't' || *p == 'f' || *p == '-' || isdigit((unsigned char)*p)) {
            char token[64];
            size_t n = 0;
            while (*p && *p != ',' && *p != '}' && !isspace((unsigned char)*p)) {
                if (n + 1 < sizeof(token)) {
                    token[n++] = *p;
                }
                p++;
            }
            token[n] = '\0';
            if (strcmp(token, "true") == 0) {
                apply_int(cfg, key, 1);
            } else if (strcmp(token, "false") == 0) {
                apply_int(cfg, key, 0);
            } else {
                char *end = NULL;
                long value = strtol(token, &end, 10);
                if (end && *end == '\0') {
                    apply_int(cfg, key, value);
                }
            }
        } else {
            return 0;
        }
        skip_ws(&p);
        if (*p == ',') {
            p++;
            continue;
        }
        if (*p == '}') {
            return 1;
        }
        return 0;
    }
}

static int mkdir_p(const char *path) {
    char tmp[1024];
    if (strlen(path) >= sizeof(tmp)) {
        return -1;
    }
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                return -1;
            }
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    return 0;
}

bool pf_config_load(PFConfig *cfg) {
    if (!cfg) {
        return false;
    }
    pf_config_defaults(cfg);

    FILE *f = fopen(pf_config_path(), "rb");
    if (!f) {
        return false;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    long size = ftell(f);
    if (size <= 0 || size > 64 * 1024) {
        fclose(f);
        return false;
    }
    rewind(f);
    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) {
        fclose(f);
        return false;
    }
    size_t got = fread(buf, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size) {
        free(buf);
        return false;
    }
    buf[size] = '\0';
    int ok = parse_document(cfg, buf);
    free(buf);
    pf_palette_set_custom(cfg->custom_palettes);
    pf_config_clamp(cfg);
    return ok != 0;
}

bool pf_config_save(const PFConfig *cfg) {
    if (!cfg) {
        return false;
    }
    if (mkdir_p(pf_config_dir()) != 0) {
        return false;
    }
    FILE *f = fopen(pf_config_path(), "wb");
    if (!f) {
        return false;
    }
    int ok = fprintf(f,
                     "{\n"
                     "  \"default_grid\": %d,\n"
                     "  \"default_brush\": %d,\n"
                     "  \"zoom\": %d,\n"
                     "  \"show_grid\": %s,\n"
                     "  \"palette_book\": \"%s\",\n"
                     "  \"checker_light\": \"%s\",\n"
                     "  \"checker_dark\": \"%s\",\n"
                     "  \"window_width\": %d,\n"
                     "  \"window_height\": %d,\n"
                     "  \"language\": \"%s\",\n"
                     "  \"custom_palettes\": \"%s\",\n"
                     "  \"hotkeys\": \"%s\"\n"
                     "}\n",
                     cfg->default_grid, cfg->default_brush, cfg->zoom,
                     cfg->show_grid ? "true" : "false", cfg->palette_book,
                     cfg->checker_light, cfg->checker_dark, cfg->window_width,
                     cfg->window_height, cfg->language,
                     cfg->custom_palettes, cfg->hotkeys) > 0;
    if (fclose(f) != 0) {
        ok = 0;
    }
    return ok != 0;
}
