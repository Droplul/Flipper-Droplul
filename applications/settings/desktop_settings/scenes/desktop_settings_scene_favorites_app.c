#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

enum {
    FavoritesAppMoveUp,
    FavoritesAppMoveDown,
    FavoritesAppMoveTop,
    FavoritesAppRemove,
};

static void desktop_settings_scene_favorites_app_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void desktop_settings_scene_favorites_app_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, app->favorite_apps[app->favorite_edit_idx]);
    submenu_add_item(
        app->submenu,
        "Move up",
        FavoritesAppMoveUp,
        desktop_settings_scene_favorites_app_callback,
        app);
    submenu_add_item(
        app->submenu,
        "Move down",
        FavoritesAppMoveDown,
        desktop_settings_scene_favorites_app_callback,
        app);
    submenu_add_item(
        app->submenu,
        "Move to top",
        FavoritesAppMoveTop,
        desktop_settings_scene_favorites_app_callback,
        app);
    submenu_add_item(
        app->submenu,
        "Remove",
        FavoritesAppRemove,
        desktop_settings_scene_favorites_app_callback,
        app);
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_favorites_app_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) {
        return false;
    }

    const size_t idx = app->favorite_edit_idx;
    char tmp[MAINMENU_APP_NAME_MAX];

    if(event.event == FavoritesAppMoveUp && idx > 0) {
        memcpy(tmp, app->favorite_apps[idx], MAINMENU_APP_NAME_MAX);
        memcpy(app->favorite_apps[idx], app->favorite_apps[idx - 1], MAINMENU_APP_NAME_MAX);
        memcpy(app->favorite_apps[idx - 1], tmp, MAINMENU_APP_NAME_MAX);
        app->favorite_edit_idx = idx - 1;
    } else if(event.event == FavoritesAppMoveDown && (idx + 1) < app->favorite_apps_count) {
        memcpy(tmp, app->favorite_apps[idx], MAINMENU_APP_NAME_MAX);
        memcpy(app->favorite_apps[idx], app->favorite_apps[idx + 1], MAINMENU_APP_NAME_MAX);
        memcpy(app->favorite_apps[idx + 1], tmp, MAINMENU_APP_NAME_MAX);
        app->favorite_edit_idx = idx + 1;
    } else if(event.event == FavoritesAppMoveTop && idx > 0) {
        memcpy(tmp, app->favorite_apps[idx], MAINMENU_APP_NAME_MAX);
        memmove(app->favorite_apps[1], app->favorite_apps[0], idx * MAINMENU_APP_NAME_MAX);
        memcpy(app->favorite_apps[0], tmp, MAINMENU_APP_NAME_MAX);
        app->favorite_edit_idx = 0;
    } else if(event.event == FavoritesAppRemove) {
        favorite_apps_remove(app->favorite_apps, &app->favorite_apps_count, idx);
    }

    favorite_apps_save(app->favorite_apps, app->favorite_apps_count);
    scene_manager_previous_scene(app->scene_manager);
    return true;
}

void desktop_settings_scene_favorites_app_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
}
