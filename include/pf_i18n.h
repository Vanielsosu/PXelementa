/*
 * PXelementa - runtime UI translations.
 *
 * The interface language is stored in the shared settings file.  The
 * editor and the settings window both offer the same top-ten world
 * languages.  English strings double as translation keys, so adding a
 * new key is as simple as wrapping the visible text with pf_tr().
 */
#ifndef PF_I18N_H
#define PF_I18N_H

#include <stdbool.h>

#define PF_LANGUAGE_COUNT 10

/* Native language names, in the order used by the language selectors. */
const char *pf_ui_language_code(int index);
const char *pf_ui_language_native_name(int index);

bool pf_language_valid(const char *code);
int pf_language_index(const char *code);
void pf_i18n_set_language(const char *code);
const char *pf_i18n_language(void);

/* Translate an English UI string.  Unknown strings are returned as-is. */
const char *pf_tr(const char *english);

#endif /* PF_I18N_H */
