#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

enum {
    FavoritesIndexAdd = 0x100,
    FavoritesIndexClear,
};

static void desktop_settings_scene_favorites_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void desktop_settings_scene_favorites_reload(DesktopSettingsApp* app) {
    if(app->favorite_apps_count == 0 && app->favorite_apps[0][0] == '\0') {
        app->favorite_apps_count = favorite_apps_load(app->favorite_apps, FAVORITE_APPS_MAX);
    }

    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, "Favorites");
    for(size_t i = 0; i < app->favorite_apps_count; i++) {
        submenu_add_item(
            app->submenu, app->favorite_apps[i], i, desktop_settings_scene_favorites_callback, app);
    }
    if(app->favorite_apps_count < FAVORITE_APPS_MAX) {
        submenu_add_item(
            app->submenu,
            "Add app",
            FavoritesIndexAdd,
            desktop_settings_scene_favorites_callback,
            app);
    }
    if(app->favorite_apps_count > 0) {
        submenu_add_item(
            app->submenu,
            "Clear all",
            FavoritesIndexClear,
            desktop_settings_scene_favorites_callback,
            app);
    }
}

void desktop_settings_scene_favorites_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    app->favorite_apps_count = favorite_apps_load(app->favorite_apps, FAVORITE_APPS_MAX);
    desktop_settings_scene_favorites_reload(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_favorites_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == FavoritesIndexAdd) {
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneFavoritesAdd);
        } else if(event.event == FavoritesIndexClear) {
            app->favorite_apps_count = 0;
            memset(app->favorite_apps, 0, sizeof(app->favorite_apps));
            favorite_apps_save(app->favorite_apps, app->favorite_apps_count);
            desktop_settings_scene_favorites_reload(app);
        } else if(event.event < app->favorite_apps_count) {
            app->favorite_edit_idx = event.event;
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneFavoritesApp);
        }
    }
    return consumed;
}

void desktop_settings_scene_favorites_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    favorite_apps_save(app->favorite_apps, app->favorite_apps_count);
    submenu_reset(app->submenu);
}
