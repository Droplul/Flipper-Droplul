#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

enum {
    MainMenuAppMoveUp,
    MainMenuAppMoveDown,
    MainMenuAppFavorite,
    MainMenuAppHide,
};

static void desktop_settings_scene_mainmenu_app_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void desktop_settings_scene_mainmenu_app_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, app->mainmenu_apps[app->mainmenu_edit_idx]);
    submenu_add_item(
        app->submenu, "Move up", MainMenuAppMoveUp, desktop_settings_scene_mainmenu_app_callback, app);
    submenu_add_item(
        app->submenu,
        "Move down",
        MainMenuAppMoveDown,
        desktop_settings_scene_mainmenu_app_callback,
        app);
    submenu_add_item(
        app->submenu,
        "Favorite (top)",
        MainMenuAppFavorite,
        desktop_settings_scene_mainmenu_app_callback,
        app);
    submenu_add_item(
        app->submenu, "Hide", MainMenuAppHide, desktop_settings_scene_mainmenu_app_callback, app);
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_mainmenu_app_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type != SceneManagerEventTypeCustom) {
        return false;
    }
    consumed = true;
    const size_t idx = app->mainmenu_edit_idx;
    char tmp[MAINMENU_APP_NAME_MAX];

    if(event.event == MainMenuAppMoveUp && idx > 0) {
        memcpy(tmp, app->mainmenu_apps[idx], MAINMENU_APP_NAME_MAX);
        memcpy(app->mainmenu_apps[idx], app->mainmenu_apps[idx - 1], MAINMENU_APP_NAME_MAX);
        memcpy(app->mainmenu_apps[idx - 1], tmp, MAINMENU_APP_NAME_MAX);
        app->mainmenu_edit_idx = idx - 1;
    } else if(event.event == MainMenuAppMoveDown && (idx + 1) < app->mainmenu_apps_count) {
        memcpy(tmp, app->mainmenu_apps[idx], MAINMENU_APP_NAME_MAX);
        memcpy(app->mainmenu_apps[idx], app->mainmenu_apps[idx + 1], MAINMENU_APP_NAME_MAX);
        memcpy(app->mainmenu_apps[idx + 1], tmp, MAINMENU_APP_NAME_MAX);
        app->mainmenu_edit_idx = idx + 1;
    } else if(event.event == MainMenuAppFavorite && idx > 0) {
        memcpy(tmp, app->mainmenu_apps[idx], MAINMENU_APP_NAME_MAX);
        memmove(
            app->mainmenu_apps[1],
            app->mainmenu_apps[0],
            idx * MAINMENU_APP_NAME_MAX);
        memcpy(app->mainmenu_apps[0], tmp, MAINMENU_APP_NAME_MAX);
        app->mainmenu_edit_idx = 0;
    } else if(event.event == MainMenuAppHide && app->mainmenu_apps_count > 1) {
        if((idx + 1) < app->mainmenu_apps_count) {
            memmove(
                app->mainmenu_apps[idx],
                app->mainmenu_apps[idx + 1],
                (app->mainmenu_apps_count - idx - 1) * MAINMENU_APP_NAME_MAX);
        }
        app->mainmenu_apps_count--;
        memset(app->mainmenu_apps[app->mainmenu_apps_count], 0, MAINMENU_APP_NAME_MAX);
    }

    mainmenu_apps_save(app->mainmenu_apps, app->mainmenu_apps_count);
    scene_manager_previous_scene(app->scene_manager);
    return consumed;
}

void desktop_settings_scene_mainmenu_app_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
}
