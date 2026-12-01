/*
 * PXelementa - shared configuration.
 *
 * The C editor and the C# settings window read and write the same small
 * JSON document.  Defaults live here; the settings application mirrors
 * this file's schema (see settings/AppConfig.cs).
 */
#ifndef PF_CONFIG_H
#define PF_CONFIG_H

#include <stdbool.h>

typedef struct {
    int default_grid;       /* 16, 32 or 64 */
    int default_brush;      /* 1..8 */
    int zoom;               /* 1..32 */
    bool show_grid;
    char palette_book[64];
    char checker_light[10]; /* #RRGGBB */
    char checker_dark[10];  /* #RRGGBB */
    int window_width;
    int window_height;
    char language[8];           /* en, es, zh, hi, ar, pt, ru, ja, fr, de */
    char custom_palettes[2048]; /* Name=#RRGGBB,#RRGGBB;Name2=... */
    char hotkeys[1024];         /* new=Ctrl+N;open=Ctrl+O;... */
} PFConfig;

void pf_config_defaults(PFConfig *cfg);
void pf_config_clamp(PFConfig *cfg);

const char *pf_config_dir(void);
const char *pf_config_path(void);

/* Default project/export folder: $PXELEMENTA_OUTPUT_DIR, else
 * ~/Documents/pxelem.  pf_output_dir_ensure() creates it on demand. */
const char *pf_output_dir(void);
bool pf_output_dir_ensure(void);

/* Returns true when settings.json existed and was parsed.  Missing files
 * simply keep the defaults. */
bool pf_config_load(PFConfig *cfg);
bool pf_config_save(const PFConfig *cfg);

#endif /* PF_CONFIG_H */
