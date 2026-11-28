/* Settings -> Theme: one switch for animations, boot screen, menu icons,
 * passport background, level-up animation and sounds. Packs are discovered
 * at runtime in /ext/dolphin_themes/<id>/theme.txt (any number). */
#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/variable_item_list.h>
#include <flipper_format/flipper_format.h>
#include <storage/storage.h>
#include <theme/theme.h>
#include <theme/theme_logic.h>
#include <sound_theme/sound_theme.h>

#define TAG "ThemeSettings"

#define THEME_PACKS_MAX 128

typedef struct {
    FuriString* id;
    FuriString* name;
} ThemePack;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    VariableItemList* list;
    VariableItem* active_item;
    ThemeSettings settings;
    ThemePack packs[THEME_PACKS_MAX + 1]; /* [0] = Off */
    uint8_t pack_count;
    FuriString* active;
    FuriString* night_hours;
} ThemeSettingsApp;

enum {
    ThemeSettingsIndexTheme,
    ThemeSettingsIndexHolidays,
    ThemeSettingsIndexNight,
    ThemeSettingsIndexSounds,
    ThemeSettingsIndexAppSounds,
    ThemeSettingsIndexBoot,
    ThemeSettingsIndexPreview,
    ThemeSettingsIndexActive,
};

static const char* const on_off_text[2] = {"Off", "On"};
static const char* const auto_off_text[2] = {"Off", "Auto"};
static const char* const app_sounds_text[SoundThemeAppsModeCount] = {
    "Off",
    "Launch",
    "Launch+Exit"};

static void theme_settings_scan(ThemeSettingsApp* app) {
    app->packs[0].id = furi_string_alloc_set("");
    app->packs[0].name = furi_string_alloc_set("Off");
    app->pack_count = 1;

    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* dir = storage_file_alloc(storage);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    FuriString* path = furi_string_alloc();
    FuriString* value = furi_string_alloc();
    char name[THEME_ID_SIZE];
    FileInfo info;

    if(storage_dir_open(dir, THEME_ROOT_DIR)) {
        while(app->pack_count <= THEME_PACKS_MAX &&
              storage_dir_read(dir, &info, name, sizeof(name))) {
            if(!file_info_is_dir(&info) || name[0] == '.') continue;
            furi_string_printf(path, THEME_ROOT_DIR "/%s/" THEME_INFO_FILE, name);
            uint32_t version = 0;
            if(!flipper_format_file_open_existing(ff, furi_string_get_cstr(path))) continue;
            bool ok = flipper_format_read_header(ff, value, &version) &&
                      !furi_string_cmp_str(value, "Flipper Theme");
            if(ok) {
                ThemePack* pack = &app->packs[app->pack_count++];
                pack->id = furi_string_alloc_set(name);
                pack->name = furi_string_alloc_set(name);
                if(flipper_format_read_string(ff, "Name", value)) {
                    furi_string_set(pack->name, value);
                }
            }
            flipper_format_file_close(ff);
        }
    }
    storage_dir_close(dir);

    /* simple insertion sort by display name, keep Off first */
    for(uint8_t i = 2; i < app->pack_count; i++) {
        ThemePack tmp = app->packs[i];
        uint8_t j = i;
        while(j > 1 && furi_string_cmpi(app->packs[j - 1].name, tmp.name) > 0) {
            app->packs[j] = app->packs[j - 1];
            j--;
        }
        app->packs[j] = tmp;
    }

    /* Names wider than the value field would run into the < > arrows: shorten
     * what is shown (the pack id and the folder are untouched). */
    char fitted[THEME_DISPLAY_NAME_MAX * 4 + 1];
    for(uint8_t i = 1; i < app->pack_count; i++) {
        if(theme_logic_fit_name(
               furi_string_get_cstr(app->packs[i].name),
               fitted,
               sizeof(fitted),
               THEME_DISPLAY_NAME_MAX)) {
            furi_string_set(app->packs[i].name, fitted);
        }
    }

    furi_string_free(value);
    furi_string_free(path);
    flipper_format_free(ff);
    storage_file_free(dir);
    furi_record_close(RECORD_STORAGE);
}

static void theme_settings_apply(ThemeSettingsApp* app) {
    theme_set_settings(&app->settings);
    theme_get_active_description(app->active);
    if(app->active_item) {
        variable_item_set_current_value_text(app->active_item, furi_string_get_cstr(app->active));
    }
}

static void theme_changed(VariableItem* item) {
    ThemeSettingsApp* app = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, furi_string_get_cstr(app->packs[index].name));
    strlcpy(app->settings.theme_id, furi_string_get_cstr(app->packs[index].id), THEME_ID_SIZE);
    theme_settings_apply(app);
}

#define THEME_BOOL_CB(fn, field, texts)                              \
    static void fn(VariableItem* item) {                             \
        ThemeSettingsApp* app = variable_item_get_context(item);     \
        uint8_t index = variable_item_get_current_value_index(item); \
        variable_item_set_current_value_text(item, texts[index]);    \
        app->settings.field = index;                                 \
        theme_settings_apply(app);                                   \
    }

THEME_BOOL_CB(holidays_changed, holidays, auto_off_text)
THEME_BOOL_CB(night_changed, night, auto_off_text)
THEME_BOOL_CB(sounds_changed, sounds, on_off_text)
THEME_BOOL_CB(boot_changed, boot_screen, on_off_text)
THEME_BOOL_CB(app_sounds_changed, app_sounds, app_sounds_text)

static void theme_settings_enter(void* context, uint32_t index) {
    UNUSED(context);
    if(index == ThemeSettingsIndexPreview) {
        theme_show_boot_preview();
    }
}

static uint32_t theme_settings_exit(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

static VariableItem* theme_add_bool(
    ThemeSettingsApp* app,
    const char* label,
    bool value,
    const char* const* texts,
    VariableItemChangeCallback cb) {
    VariableItem* item = variable_item_list_add(app->list, label, 2, cb, app);
    variable_item_set_current_value_index(item, value ? 1 : 0);
    variable_item_set_current_value_text(item, texts[value ? 1 : 0]);
    return item;
}

int32_t theme_settings_app(void* p) {
    UNUSED(p);
    ThemeSettingsApp* app = malloc(sizeof(ThemeSettingsApp));
    memset(app, 0, sizeof(ThemeSettingsApp));
    app->active = furi_string_alloc();
    app->night_hours = furi_string_alloc();
    theme_get_settings(&app->settings);
    theme_settings_scan(app);

    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    app->list = variable_item_list_alloc();

    uint8_t current = 0;
    for(uint8_t i = 1; i < app->pack_count; i++) {
        if(!furi_string_cmp_str(app->packs[i].id, app->settings.theme_id)) current = i;
    }
    VariableItem* item =
        variable_item_list_add(app->list, "Theme", app->pack_count, theme_changed, app);
    variable_item_set_current_value_index(item, current);
    variable_item_set_current_value_text(item, furi_string_get_cstr(app->packs[current].name));

    theme_add_bool(app, "Holidays", app->settings.holidays, auto_off_text, holidays_changed);
    theme_add_bool(app, "Night mode", app->settings.night, auto_off_text, night_changed);
    /* Display-only: the window is computed in 24h internally (23:00-07:00). */
    theme_format_night_window(app->night_hours);
    item = variable_item_list_add(app->list, "Night", 1, NULL, app);
    variable_item_set_current_value_text(item, furi_string_get_cstr(app->night_hours));
    theme_add_bool(app, "Sounds", app->settings.sounds, on_off_text, sounds_changed);
    item = variable_item_list_add(
        app->list, "App sounds", SoundThemeAppsModeCount, app_sounds_changed, app);
    variable_item_set_current_value_index(item, app->settings.app_sounds);
    variable_item_set_current_value_text(item, app_sounds_text[app->settings.app_sounds]);
    theme_add_bool(app, "Boot screen", app->settings.boot_screen, on_off_text, boot_changed);
    variable_item_list_add(app->list, "Preview boot screen", 0, NULL, app);
    theme_get_active_description(app->active);
    app->active_item = variable_item_list_add(app->list, "Active", 1, NULL, app);
    variable_item_set_current_value_text(app->active_item, furi_string_get_cstr(app->active));
    variable_item_list_set_enter_callback(app->list, theme_settings_enter, app);

    View* view = variable_item_list_get_view(app->list);
    view_set_previous_callback(view, theme_settings_exit);
    view_dispatcher_add_view(app->view_dispatcher, 0, view);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(app->view_dispatcher, 0);
    view_dispatcher_run(app->view_dispatcher);

    if(!theme_settings_save(&app->settings)) {
        FURI_LOG_E(TAG, "Failed to save " THEME_SETTINGS_PATH);
    }

    view_dispatcher_remove_view(app->view_dispatcher, 0);
    variable_item_list_free(app->list);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);
    for(uint8_t i = 0; i < app->pack_count; i++) {
        furi_string_free(app->packs[i].id);
        furi_string_free(app->packs[i].name);
    }
    furi_string_free(app->active);
    furi_string_free(app->night_hours);
    free(app);
    return 0;
}
