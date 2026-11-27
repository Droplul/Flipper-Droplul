#pragma once

#include <gui/icon.h>
#include <storage/storage.h>
#include <stddef.h>
#include <stdbool.h>

#define MAINMENU_APPS_PATH     INT_PATH(".mainmenu_apps.txt")
#define MAINMENU_APPS_VERSION  1
#define MAINMENU_APPS_MAX      24
#define MAINMENU_APP_NAME_MAX  32

/** Load the user's main-menu order. Returns 0 if the file is missing or invalid. */
size_t mainmenu_apps_load(char names[][MAINMENU_APP_NAME_MAX], size_t max);

/** Write the current main-menu order (Momentum-compatible MenuAppList v1). */
bool mainmenu_apps_save(char names[][MAINMENU_APP_NAME_MAX], size_t count);

/** Built-in default order: external menu apps, then official apps. */
void mainmenu_apps_defaults(char names[][MAINMENU_APP_NAME_MAX], size_t* count);

/** Look up a visible name in the built-in app tables. */
bool mainmenu_apps_lookup(const char* name, const Icon** icon, const char** start_name);

/** Fill names with every built-in app that is not already in the visible list. */
size_t mainmenu_apps_hidden(
    const char visible[][MAINMENU_APP_NAME_MAX],
    size_t visible_count,
    char hidden[][MAINMENU_APP_NAME_MAX],
    size_t max);
