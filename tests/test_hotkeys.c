#include "pf_hotkeys.h"

#include <glib.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(bool cond, const char *message) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

int main(void) {
    char encoded[1024];
    pf_hotkeys_defaults(encoded, sizeof(encoded));
    check(strstr(encoded, "new=Ctrl+N") != NULL, "defaults contain new");
    check(strstr(encoded, "redo=Ctrl+Shift+Z") != NULL, "defaults contain redo");
    check(strcmp(pf_hotkey_lookup(encoded, "noise"), "Ctrl+Shift+N") == 0,
          "lookup noise");
    check(strcmp(pf_hotkey_lookup(encoded, "missing"), "") == 0,
          "lookup missing");

    check(pf_hotkey_valid("Ctrl+Shift+Z"), "valid ctrl shift");
    check(pf_hotkey_valid("Alt+F4"), "valid alt f4");
    check(!pf_hotkey_valid("Z"), "reject modifierless key");
    check(!pf_hotkey_valid("Ctrl+Shift+"), "reject trailing plus");
    check(!pf_hotkey_valid("Ctrl+Shift+Z+Q"), "reject two keys");
    check(!pf_hotkey_valid("Ctrl+Banana"), "reject unknown key");

    char accel[64];
    check(pf_hotkey_to_gtk("Ctrl+Shift+Z", accel, sizeof(accel)), "convert");
    check(strcmp(accel, "<Primary><Shift>z") == 0, "converted value");
    check(pf_hotkey_to_gtk("Ctrl+BackSpace", accel, sizeof(accel)), "convert backspace");
    check(strcmp(accel, "<Primary>BackSpace") == 0, "backspace value");
    check(!pf_hotkey_to_gtk("Q", accel, sizeof(accel)), "convert rejects");

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("OK: hotkey checks passed\n");
    return 0;
}
