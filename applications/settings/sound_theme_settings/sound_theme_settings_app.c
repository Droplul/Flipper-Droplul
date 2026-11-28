#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>
#include <sound_theme/sound_theme.h>

typedef struct {
    SoundTheme* sound_theme;
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    VariableItemList* list;
    SoundThemeSettings settings;
    uint8_t count_total; /* 1 (uit) + sound_themes_count */
} SoundThemeSettingsApp;

static const char* const boot_text[] = {"OFF", "ON"};
static const char* const apps_text[SoundThemeAppsModeCount] = {"OFF", "Launch", "Launch+Exit"};

static void theme_changed(VariableItem* item) {
    SoundThemeSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, index == 0 ? "OFF" : sound_themes[index - 1].title);
    app->settings.theme = index;
    sound_theme_set_settings(app->sound_theme, &app->settings);
    /* preview: korte launch-blip (volgt volume + stealth) */
    sound_theme_preview(app->sound_theme, index, SoundThemeKindLaunch);
}

static void boot_changed(VariableItem* item) {
    SoundThemeSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, boot_text[index]);
    app->settings.boot = index;
    sound_theme_set_settings(app->sound_theme, &app->settings);
    if(index && app->settings.theme) {
        sound_theme_preview(app->sound_theme, app->settings.theme, SoundThemeKindBoot);
    }
}

static void apps_changed(VariableItem* item) {
    SoundThemeSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, apps_text[index]);
    app->settings.apps = index;
    sound_theme_set_settings(app->sound_theme, &app->settings);
    if(app->settings.theme) {
        sound_theme_preview(app->sound_theme, app->settings.theme, SoundThemeKindExit);
    }
}

static uint32_t sound_theme_settings_exit(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

int32_t sound_theme_settings_app(void* p) {
    UNUSED(p);
    SoundThemeSettingsApp* app = malloc(sizeof(SoundThemeSettingsApp));
    app->sound_theme = furi_record_open(RECORD_SOUND_THEME);
    app->gui = furi_record_open(RECORD_GUI);
    sound_theme_get_settings(app->sound_theme, &app->settings);

    app->list = variable_item_list_alloc();
    View* view = variable_item_list_get_view(app->list);
    view_set_previous_callback(view, sound_theme_settings_exit);

    VariableItem* item;

    item = variable_item_list_add(
        app->list, "Sound theme", 1 + sound_themes_count, theme_changed, app);
    variable_item_set_current_value_index(item, app->settings.theme);
    variable_item_set_current_value_text(
        item, app->settings.theme == 0 ? "OFF" : sound_themes[app->settings.theme - 1].title);

    item = variable_item_list_add(app->list, "Boot sound", 2, boot_changed, app);
    variable_item_set_current_value_index(item, app->settings.boot ? 1 : 0);
    variable_item_set_current_value_text(item, boot_text[app->settings.boot ? 1 : 0]);

    item = variable_item_list_add(
        app->list, "App sounds", SoundThemeAppsModeCount, apps_changed, app);
    variable_item_set_current_value_index(item, app->settings.apps);
    variable_item_set_current_value_text(item, apps_text[app->settings.apps]);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_add_view(app->view_dispatcher, 0, view);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(app->view_dispatcher, 0);
    view_dispatcher_run(app->view_dispatcher);

    view_dispatcher_remove_view(app->view_dispatcher, 0);
    variable_item_list_free(app->list);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_SOUND_THEME);
    free(app);
    return 0;
}
