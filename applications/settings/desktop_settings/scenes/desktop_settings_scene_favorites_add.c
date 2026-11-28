#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

static void desktop_settings_scene_favorites_add_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void desktop_settings_scene_favorites_add_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    char (*available)[MAINMENU_APP_NAME_MAX] = malloc(MAINMENU_APPS_MAX * MAINMENU_APP_NAME_MAX);
    furi_check(available);
    size_t available_count = mainmenu_apps_hidden(
        app->favorite_apps, app->favorite_apps_count, available, MAINMENU_APPS_MAX);

    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, available_count ? "Add to Favorites" : "All apps pinned");
    for(size_t i = 0; i < available_count; i++) {
        submenu_add_item(
            app->submenu,
            available[i],
            i,
            desktop_settings_scene_favorites_add_callback,
            app);
    }
    free(available);
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_favorites_add_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        char (*available)[MAINMENU_APP_NAME_MAX] = malloc(MAINMENU_APPS_MAX * MAINMENU_APP_NAME_MAX);
        furi_check(available);
        size_t available_count = mainmenu_apps_hidden(
            app->favorite_apps, app->favorite_apps_count, available, MAINMENU_APPS_MAX);
        if(event.event < available_count) {
            favorite_apps_add(app->favorite_apps, &app->favorite_apps_count, available[event.event]);
            favorite_apps_save(app->favorite_apps, app->favorite_apps_count);
        }
        free(available);
        scene_manager_previous_scene(app->scene_manager);
    }
    return consumed;
}

void desktop_settings_scene_favorites_add_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
}
