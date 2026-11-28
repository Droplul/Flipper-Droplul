#include <applications.h>
#include <lib/toolbox/value_index.h>

#include "../desktop_settings_app.h"
#include "desktop_settings_scene.h"

typedef enum {
    DesktopSettingsPinSetup = 0,
    DesktopSettingsAutoLockDelay,
    DesktopSettingsLockOnBoot,
    DesktopSettingsLockscreenTime,
    DesktopSettingsLockscreenPrompt,
    DesktopSettingsLockscreenPowerOff,
    DesktopSettingsBatteryView,
    DesktopSettingsClockDisplay,
    DesktopSettingsChangeName,
    DesktopSettingsMainMenu,
    DesktopSettingsFavorites,
    DesktopSettingsFavoriteApps,
    DesktopSettingsHappyMode,
} DesktopSettingsEntry;

#define AUTO_LOCK_DELAY_COUNT 6
static const char* const auto_lock_delay_text[AUTO_LOCK_DELAY_COUNT] = {
    "OFF",
    "30s",
    "60s",
    "2min",
    "5min",
    "10min",
};
static const uint32_t auto_lock_delay_value[AUTO_LOCK_DELAY_COUNT] =
    {0, 30000, 60000, 120000, 300000, 600000};

#define CLOCK_ENABLE_COUNT 2
const char* const clock_enable_text[CLOCK_ENABLE_COUNT] = {
    "OFF",
    "ON",
};

const uint32_t clock_enable_value[CLOCK_ENABLE_COUNT] = {0, 1};

#define BATTERY_VIEW_COUNT BatteryViewCount
static const char* const battery_view_text[BATTERY_VIEW_COUNT] = {
    "OFF",
    "Bar",
    "%",
    "Inv. %",
    "Retro 3",
    "Retro 5",
    "Bar %",
};

static void desktop_settings_scene_start_var_list_enter_callback(void* context, uint32_t index) {
    DesktopSettingsApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void desktop_settings_scene_start_battery_view_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    if(index >= BATTERY_VIEW_COUNT) {
        index = BatteryViewBarPercent;
    }
    variable_item_set_current_value_text(item, battery_view_text[index]);
    app->settings.battery_view = index;
}

static void desktop_settings_scene_start_clock_enable_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_text(item, clock_enable_text[index]);
    app->settings.display_clock = index;
}

static void desktop_settings_scene_start_auto_lock_delay_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);

    variable_item_set_current_value_text(item, auto_lock_delay_text[index]);
    app->settings.auto_lock_delay_ms = auto_lock_delay_value[index];
}

static void desktop_settings_scene_start_bool_changed(VariableItem* item, uint8_t* field) {
    uint8_t index = variable_item_get_current_value_index(item);
    *field = index ? 1 : 0;
    variable_item_set_current_value_text(item, *field ? "ON" : "OFF");
}

static void desktop_settings_scene_start_lock_on_boot_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    desktop_settings_scene_start_bool_changed(item, &app->settings.lock_on_boot);
}

static void desktop_settings_scene_start_lockscreen_time_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    desktop_settings_scene_start_bool_changed(item, &app->settings.lockscreen_time);
}

static void desktop_settings_scene_start_lockscreen_prompt_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    desktop_settings_scene_start_bool_changed(item, &app->settings.lockscreen_prompt);
}

static void desktop_settings_scene_start_lockscreen_poweroff_changed(VariableItem* item) {
    DesktopSettingsApp* app = variable_item_get_context(item);
    desktop_settings_scene_start_bool_changed(item, &app->settings.lockscreen_poweroff);
}

static void desktop_settings_scene_start_add_bool_item(
    VariableItemList* list,
    const char* label,
    uint8_t value,
    VariableItemChangeCallback cb,
    void* ctx) {
    VariableItem* item = variable_item_list_add(list, label, 2, cb, ctx);
    variable_item_set_current_value_index(item, value ? 1 : 0);
    variable_item_set_current_value_text(item, value ? "ON" : "OFF");
}

void desktop_settings_scene_start_on_enter(void* context) {
    DesktopSettingsApp* app = context;
    VariableItemList* variable_item_list = app->variable_item_list;

    VariableItem* item;
    uint8_t value_index;

    variable_item_list_add(variable_item_list, "PIN Setup", 1, NULL, NULL);

    item = variable_item_list_add(
        variable_item_list,
        "Auto Lock Time",
        AUTO_LOCK_DELAY_COUNT,
        desktop_settings_scene_start_auto_lock_delay_changed,
        app);

    value_index = value_index_uint32(
        app->settings.auto_lock_delay_ms, auto_lock_delay_value, AUTO_LOCK_DELAY_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, auto_lock_delay_text[value_index]);

    desktop_settings_scene_start_add_bool_item(
        variable_item_list,
        "Lock on Boot",
        app->settings.lock_on_boot,
        desktop_settings_scene_start_lock_on_boot_changed,
        app);
    desktop_settings_scene_start_add_bool_item(
        variable_item_list,
        "Lockscreen Clock",
        app->settings.lockscreen_time,
        desktop_settings_scene_start_lockscreen_time_changed,
        app);
    desktop_settings_scene_start_add_bool_item(
        variable_item_list,
        "Lockscreen Hint",
        app->settings.lockscreen_prompt,
        desktop_settings_scene_start_lockscreen_prompt_changed,
        app);
    desktop_settings_scene_start_add_bool_item(
        variable_item_list,
        "Power Off when Locked",
        app->settings.lockscreen_poweroff,
        desktop_settings_scene_start_lockscreen_poweroff_changed,
        app);

    item = variable_item_list_add(
        variable_item_list,
        "Battery View",
        BATTERY_VIEW_COUNT,
        desktop_settings_scene_start_battery_view_changed,
        app);
    value_index = app->settings.battery_view;
    if(value_index >= BATTERY_VIEW_COUNT) {
        value_index = BatteryViewBarPercent;
        app->settings.battery_view = value_index;
    }
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, battery_view_text[value_index]);

    item = variable_item_list_add(
        variable_item_list,
        "Show Clock",
        CLOCK_ENABLE_COUNT,
        desktop_settings_scene_start_clock_enable_changed,
        app);

    value_index =
        value_index_uint32(app->settings.display_clock, clock_enable_value, CLOCK_ENABLE_COUNT);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, clock_enable_text[value_index]);

    variable_item_list_add(variable_item_list, "Change Flipper Name", 1, NULL, NULL);

    variable_item_list_add(variable_item_list, "Main Menu", 1, NULL, NULL);

    variable_item_list_add(variable_item_list, "Favorites", 1, NULL, NULL);

    variable_item_list_add(variable_item_list, "Desktop Shortcuts", 1, NULL, NULL);

    variable_item_list_add(variable_item_list, "Happy Mode", 1, NULL, NULL);

    variable_item_list_set_enter_callback(
        variable_item_list, desktop_settings_scene_start_var_list_enter_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, DesktopSettingsAppViewVarItemList);
}

bool desktop_settings_scene_start_on_event(void* context, SceneManagerEvent event) {
    DesktopSettingsApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        switch(event.event) {
        case DesktopSettingsPinSetup:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppScenePinMenu);
            break;

        case DesktopSettingsChangeName:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneChangeName);
            break;

        case DesktopSettingsMainMenu:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneMainMenu);
            break;

        case DesktopSettingsFavorites:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneFavorites);
            break;

        case DesktopSettingsFavoriteApps:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneQuickAppsMenu);
            break;

        case DesktopSettingsHappyMode:
            scene_manager_next_scene(app->scene_manager, DesktopSettingsAppSceneHappyMode);
            break;

        default:
            break;
        }
        consumed = true;
    }
    return consumed;
}

void desktop_settings_scene_start_on_exit(void* context) {
    DesktopSettingsApp* app = context;
    variable_item_list_reset(app->variable_item_list);
}
