#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

static void desktop_settings_scene_mainmenu_add_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void desktop_settings_scene_mainmenu_add_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    char hidden[MAINMENU_APPS_MAX][MAINMENU_APP_NAME_MAX];
    size_t hidden_count = mainmenu_apps_hidden(
        app->mainmenu_apps, app->mainmenu_apps_count, hidden, MAINMENU_APPS_MAX);

    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, hidden_count ? "Add hidden app" : "Nothing hidden");
    for(size_t i = 0; i < hidden_count; i++) {
        submenu_add_item(
            app->submenu,
            hidden[i],
            i,
            desktop_settings_scene_mainmenu_add_callback,
            app);
    }
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_mainmenu_add_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        char hidden[MAINMENU_APPS_MAX][MAINMENU_APP_NAME_MAX];
        size_t hidden_count = mainmenu_apps_hidden(
            app->mainmenu_apps, app->mainmenu_apps_count, hidden, MAINMENU_APPS_MAX);
        if(event.event < hidden_count && app->mainmenu_apps_count < MAINMENU_APPS_MAX) {
            strlcpy(
                app->mainmenu_apps[app->mainmenu_apps_count],
                hidden[event.event],
                MAINMENU_APP_NAME_MAX);
            app->mainmenu_apps_count++;
            mainmenu_apps_save(app->mainmenu_apps, app->mainmenu_apps_count);
        }
        scene_manager_previous_scene(app->scene_manager);
    }
    return consumed;
}

void desktop_settings_scene_mainmenu_add_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    submenu_reset(app->submenu);
}
