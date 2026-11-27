#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

enum {
    MainMenuIndexAdd = 0x100,
    MainMenuIndexReset,
};

static void desktop_settings_scene_mainmenu_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void desktop_settings_scene_mainmenu_reload(DesktopSettingsApp* app) {
    if(app->mainmenu_apps_count == 0) {
        app->mainmenu_apps_count = mainmenu_apps_load(app->mainmenu_apps, MAINMENU_APPS_MAX);
        if(app->mainmenu_apps_count == 0) {
            mainmenu_apps_defaults(app->mainmenu_apps, &app->mainmenu_apps_count);
        }
    }

    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, "Main Menu");
    for(size_t i = 0; i < app->mainmenu_apps_count; i++) {
        submenu_add_item(
            app->submenu,
            app->mainmenu_apps[i],
            i,
            desktop_settings_scene_mainmenu_callback,
            app);
    }
    submenu_add_item(
        app->submenu, "Add hidden app", MainMenuIndexAdd, desktop_settings_scene_mainmenu_callback, app);
    submenu_add_item(
        app->submenu,
        "Reset to default",
        MainMenuIndexReset,
        desktop_settings_scene_mainmenu_callback,
        app);
}

void desktop_settings_scene_mainmenu_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    desktop_settings_scene_mainmenu_reload(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewMenu);
}

bool desktop_settings_scene_mainmenu_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        consumed = true;
        if(event.event == MainMenuIndexAdd) {
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneMainMenuAdd);
        } else if(event.event == MainMenuIndexReset) {
            mainmenu_apps_defaults(app->mainmenu_apps, &app->mainmenu_apps_count);
            mainmenu_apps_save(app->mainmenu_apps, app->mainmenu_apps_count);
            desktop_settings_scene_mainmenu_reload(app);
        } else if(event.event < app->mainmenu_apps_count) {
            app->mainmenu_edit_idx = event.event;
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneMainMenuApp);
        }
    }
    return consumed;
}

void desktop_settings_scene_mainmenu_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    mainmenu_apps_save(app->mainmenu_apps, app->mainmenu_apps_count);
    submenu_reset(app->submenu);
}
