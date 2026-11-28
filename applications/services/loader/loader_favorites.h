#pragma once

#include "loader_menu_apps.h"

#define FAVORITE_APPS_PATH    INT_PATH(".favorite_apps.txt")
#define FAVORITE_APPS_VERSION 1
#define FAVORITE_APPS_MAX     12

/** Load pinned favorites. Returns 0 if the file is missing or invalid. */
size_t favorite_apps_load(char names[][MAINMENU_APP_NAME_MAX], size_t max);

/** Write the current favorites list. */
bool favorite_apps_save(char names[][MAINMENU_APP_NAME_MAX], size_t count);

bool favorite_apps_contains(
    const char names[][MAINMENU_APP_NAME_MAX],
    size_t count,
    const char* name);

/** Add a name if it is a known app and not already listed. */
bool favorite_apps_add(char names[][MAINMENU_APP_NAME_MAX], size_t* count, const char* name);

void favorite_apps_remove(char names[][MAINMENU_APP_NAME_MAX], size_t* count, size_t index);
