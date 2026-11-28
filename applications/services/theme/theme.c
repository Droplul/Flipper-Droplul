#include "theme.h"
#include "theme_logic.h"

#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/icon_i.h>
#include <core/dangerous_defines.h>
#include <flipper_format/flipper_format.h>
#include <notification/notification.h>
#include <notification/notification_app.h>
#include <toolbox/saved_struct.h>
#include <datetime/datetime.h>
#include <locale/locale.h>
#include <desktop/desktop_settings.h>
#include <sound_theme/sound_theme.h>

#define TAG "Theme"

#define THEME_SETTINGS_MAGIC   0x54
#define THEME_SETTINGS_VERSION 2

#define THEME_MENU_ICONS_MAX  32
#define THEME_RECHECK_MS      60000
#define THEME_SD_WAIT_MS      5000
#define THEME_BOOT_FRAMES_MAX 24
#define THEME_LEVELUP_MAX     32

typedef enum {
    ThemeMsgTypeSound,
    ThemeMsgTypeBootPreview,
    ThemeMsgTypeRecheck,
    ThemeMsgTypeSyncSound,
    ThemeMsgTypeSoundWake,
} ThemeMsgType;

typedef struct {
    ThemeMsgType type;
    ThemeSound sound;
} ThemeMsg;

struct Theme {
    FuriMutex* mutex;
    FuriPubSub* pubsub;
    FuriMessageQueue* queue;
    ThemeSettings settings;
    char chain[THEME_CHAIN_MAX][THEME_ID_SIZE];
    uint8_t chain_len;
    volatile uint32_t generation;
};

struct ThemeMenuIcons {
    uint8_t count;
    Icon* icons[THEME_MENU_ICONS_MAX];
};

typedef struct {
    char slug[40];
    Icon* icon;
} ThemeMenuIconEntry;

typedef struct {
    FuriMutex* mutex;
    uint32_t generation;
    uint8_t count;
    uint8_t open_menus; /**< live ThemeMenuIcons users; icons are only freed at 0 */
    /* On the heap while icons are cached, not a 1.4 KB static: static RAM comes off the heap for
     * good, for every app, whether or not a menu with themed icons is open. */
    ThemeMenuIconEntry* entries;
} ThemeMenuIconCache;

static ThemeMenuIconCache theme_menu_icon_cache;

static void theme_menu_icon_cache_reset(void) {
    for(uint8_t i = 0; i < theme_menu_icon_cache.count; i++) {
        theme_icon_free(theme_menu_icon_cache.entries[i].icon);
    }
    free(theme_menu_icon_cache.entries);
    theme_menu_icon_cache.entries = NULL;
    theme_menu_icon_cache.count = 0;
}

static Theme* theme_instance = NULL;
/* Owned by the theme service thread, which also plays its sounds (no second thread/stack). */
static SoundTheme* theme_sound_instance = NULL;

/* ------------------------------------------------------------------------ */
/* Settings                                                                  */
/* ------------------------------------------------------------------------ */

static void theme_settings_default(ThemeSettings* settings) {
    memset(settings, 0, sizeof(ThemeSettings));
    settings->holidays = true;
    settings->night = true;
    settings->sounds = true;
    settings->boot_screen = true;
    settings->app_sounds = SoundThemeAppsLaunch;
}

void theme_settings_load(ThemeSettings* settings) {
    furi_check(settings);
    if(!saved_struct_load(
           THEME_SETTINGS_PATH,
           settings,
           sizeof(ThemeSettings),
           THEME_SETTINGS_MAGIC,
           THEME_SETTINGS_VERSION)) {
        theme_settings_default(settings);
    }
    settings->theme_id[THEME_ID_SIZE - 1] = '\0';
    if(settings->app_sounds >= SoundThemeAppsModeCount)
        settings->app_sounds = SoundThemeAppsLaunch;
}

bool theme_settings_save(const ThemeSettings* settings) {
    furi_check(settings);
    return saved_struct_save(
        THEME_SETTINGS_PATH,
        settings,
        sizeof(ThemeSettings),
        THEME_SETTINGS_MAGIC,
        THEME_SETTINGS_VERSION);
}

/* ------------------------------------------------------------------------ */
/* Holidays / night                                                          */
/* ------------------------------------------------------------------------ */

typedef struct {
    const char* id;
    uint8_t from_month;
    uint8_t from_day;
    uint8_t to_month;
    uint8_t to_day;
} ThemeHoliday;

/* First match wins. Ranges are inclusive and may wrap the year end.
 * A holiday is only used when /ext/dolphin_themes/<id>/ exists. */
static const ThemeHoliday theme_holidays[] = {
    {"newyear", 12, 31, 1, 1},
    {"christmas", 12, 6, 12, 26},
    {"sinterklaas", 11, 15, 12, 5},
    {"halloween", 10, 25, 10, 31},
    {"kingsday", 4, 26, 4, 27},
    {"valentine", 2, 13, 2, 14},
};

static bool theme_date_in_range(const DateTime* dt, const ThemeHoliday* h) {
    uint16_t now = dt->month * 100 + dt->day;
    uint16_t from = h->from_month * 100 + h->from_day;
    uint16_t to = h->to_month * 100 + h->to_day;
    if(from <= to) return (now >= from) && (now <= to);
    return (now >= from) || (now <= to);
}

/* Anonymous Gregorian algorithm (Meeus/Jones/Butcher) */
static void theme_easter_sunday(uint16_t year, uint8_t* month, uint8_t* day) {
    int a = year % 19, b = year / 100, c = year % 100, d = b / 4, e = b % 4;
    int f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;
    *month = (h + l - 7 * m + 114) / 31;
    *day = ((h + l - 7 * m + 114) % 31) + 1;
}

static const char* theme_holiday_for(const DateTime* dt) {
    for(size_t i = 0; i < COUNT_OF(theme_holidays); i++) {
        if(theme_date_in_range(dt, &theme_holidays[i])) return theme_holidays[i].id;
    }
    /* Easter: Good Friday .. Easter Monday */
    DateTime easter = {0};
    easter.year = dt->year;
    theme_easter_sunday(dt->year, &easter.month, &easter.day);
    DateTime today = *dt;
    today.hour = today.minute = today.second = 0;
    int32_t diff_days = ((int32_t)datetime_datetime_to_timestamp(&today) -
                         (int32_t)datetime_datetime_to_timestamp(&easter)) /
                        (24 * 60 * 60);
    if(diff_days >= -2 && diff_days <= 1) return "easter";
    return NULL;
}

/* Night window is always computed in 24-hour RTC hours, independent of locale. */
static bool theme_is_night(const DateTime* dt) {
    return (dt->hour >= THEME_NIGHT_START_HOUR) || (dt->hour < THEME_NIGHT_END_HOUR);
}

void theme_format_time(FuriString* out, uint8_t hour, uint8_t minute) {
    furi_check(out);
    DateTime dt = {0};
    dt.hour = hour;
    dt.minute = minute;
    locale_format_time(out, &dt, locale_get_time_format(), false);
}

void theme_format_night_window(FuriString* out) {
    furi_check(out);
    /* The Theme settings value column is ~42 px. Full "11:00 PM-07:00 AM"
     * does not fit; keep 24h as HH:MM-HH:MM and use a compact 12h form. */
    if(locale_get_time_format() == LocaleTimeFormat12h) {
        uint8_t start = THEME_NIGHT_START_HOUR;
        uint8_t endh = THEME_NIGHT_END_HOUR;
        const char* start_ap = (start >= 12) ? "PM" : "AM";
        const char* end_ap = (endh >= 12) ? "PM" : "AM";
        uint8_t sh = start % 12;
        if(sh == 0) sh = 12;
        uint8_t eh = endh % 12;
        if(eh == 0) eh = 12;
        furi_string_printf(out, "%u%s-%u%s", sh, start_ap, eh, end_ap);
    } else {
        furi_string_printf(out, "%02u:00-%02u:00", THEME_NIGHT_START_HOUR, THEME_NIGHT_END_HOUR);
    }
}

/* ------------------------------------------------------------------------ */
/* Active pack chain                                                         */
/* ------------------------------------------------------------------------ */

typedef struct {
    char ids[THEME_CHAIN_MAX][THEME_ID_SIZE];
    uint8_t len;
} ThemeChain;

static void theme_chain_add(Storage* storage, ThemeChain* chain, const char* id) {
    if(!id || !id[0] || chain->len >= THEME_CHAIN_MAX) return;
    for(uint8_t i = 0; i < chain->len; i++) {
        if(!strcmp(chain->ids[i], id)) return;
    }
    FuriString* path = furi_string_alloc_printf(THEME_ROOT_DIR "/%s", id);
    if(storage_dir_exists(storage, furi_string_get_cstr(path))) {
        strlcpy(chain->ids[chain->len++], id, THEME_ID_SIZE);
    }
    furi_string_free(path);
}

static void theme_chain_compute(const ThemeSettings* settings, ThemeChain* chain) {
    memset(chain, 0, sizeof(ThemeChain));
    if(!settings->theme_id[0]) return; /* Off: stock firmware behaviour */

    Storage* storage = furi_record_open(RECORD_STORAGE);
    if(storage_sd_status(storage) == FSE_OK) {
        DateTime dt;
        furi_hal_rtc_get_datetime(&dt);
        if(settings->night && theme_is_night(&dt)) theme_chain_add(storage, chain, THEME_NIGHT_ID);
        if(settings->holidays) theme_chain_add(storage, chain, theme_holiday_for(&dt));
        theme_chain_add(storage, chain, settings->theme_id);
    }
    furi_record_close(RECORD_STORAGE);
}

static void theme_chain_get(ThemeChain* chain) {
    memset(chain, 0, sizeof(ThemeChain));
    Theme* theme = theme_instance;
    if(!theme) return;
    furi_check(furi_mutex_acquire(theme->mutex, FuriWaitForever) == FuriStatusOk);
    chain->len = theme->chain_len;
    memcpy(chain->ids, theme->chain, sizeof(chain->ids));
    furi_mutex_release(theme->mutex);
}

/* Recompute; bump generation and notify when something changed */
static void theme_chain_update(Theme* theme, bool force_notify) {
    ThemeSettings settings;
    theme_get_settings(&settings);
    ThemeChain chain;
    theme_chain_compute(&settings, &chain);

    bool changed = force_notify;
    furi_check(furi_mutex_acquire(theme->mutex, FuriWaitForever) == FuriStatusOk);
    if(chain.len != theme->chain_len || memcmp(chain.ids, theme->chain, sizeof(chain.ids))) {
        changed = true;
        theme->chain_len = chain.len;
        memcpy(theme->chain, chain.ids, sizeof(chain.ids));
    }
    if(changed) theme->generation++;
    furi_mutex_release(theme->mutex);

    if(changed) {
        FURI_LOG_I(
            TAG, "Active chain: %u pack(s), first '%s'", chain.len, chain.len ? chain.ids[0] : "-");
        ThemeEvent event = ThemeEventChanged;
        furi_pubsub_publish(theme->pubsub, &event);
    }
}

void theme_get_settings(ThemeSettings* settings) {
    furi_check(settings);
    Theme* theme = theme_instance;
    if(!theme) {
        theme_settings_default(settings);
        return;
    }
    furi_check(furi_mutex_acquire(theme->mutex, FuriWaitForever) == FuriStatusOk);
    *settings = theme->settings;
    furi_mutex_release(theme->mutex);
}

void theme_set_settings(const ThemeSettings* settings) {
    furi_check(settings);
    Theme* theme = theme_instance;
    if(!theme) return;
    furi_check(furi_mutex_acquire(theme->mutex, FuriWaitForever) == FuriStatusOk);
    theme->settings = *settings;
    theme->settings.theme_id[THEME_ID_SIZE - 1] = '\0';
    furi_mutex_release(theme->mutex);
    theme_chain_update(theme, true);
    ThemeMsg msg = {.type = ThemeMsgTypeSyncSound};
    furi_message_queue_put(theme->queue, &msg, 0);
}

FuriPubSub* theme_get_pubsub(Theme* theme) {
    furi_check(theme);
    return theme->pubsub;
}

uint32_t theme_get_generation(void) {
    Theme* theme = theme_instance;
    return theme ? theme->generation : 0;
}

void theme_get_active_description(FuriString* out) {
    ThemeChain chain;
    theme_chain_get(&chain);
    furi_string_reset(out);
    if(!chain.len) {
        furi_string_set(out, "Off");
        return;
    }
    for(uint8_t i = 0; i < chain.len; i++) {
        if(i) furi_string_cat(out, ">");
        furi_string_cat(out, chain.ids[i]);
    }
}

/* ------------------------------------------------------------------------ */
/* Asset lookup                                                              */
/* ------------------------------------------------------------------------ */

bool theme_find_asset(const char* relative_path, FuriString* out_path) {
    ThemeChain chain;
    theme_chain_get(&chain);
    if(!chain.len) return false;

    bool found = false;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    for(uint8_t i = 0; i < chain.len && !found; i++) {
        furi_string_printf(out_path, THEME_ROOT_DIR "/%s/%s", chain.ids[i], relative_path);
        found = storage_file_exists(storage, furi_string_get_cstr(out_path));
    }
    furi_record_close(RECORD_STORAGE);
    return found;
}

bool theme_find_sound_key(const char* key, FuriString* out_path) {
    furi_check(key);
    furi_check(out_path);

    ThemeChain chain;
    theme_chain_get(&chain);
    if(!chain.len) return false;

    bool found = false;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    for(uint8_t i = 0; i < chain.len && !found; i++) {
        furi_string_printf(out_path, THEME_ROOT_DIR "/%s/%s", chain.ids[i], THEME_SOUNDS_FILE);
        if(!storage_file_exists(storage, furi_string_get_cstr(out_path))) continue;

        FlipperFormat* ff = flipper_format_file_alloc(storage);
        uint32_t count = 0;
        if(flipper_format_file_open_existing(ff, furi_string_get_cstr(out_path)) &&
           flipper_format_get_value_count(ff, key, &count) &&
           theme_logic_sound_count_usable(count)) {
            found = true;
        }
        flipper_format_free(ff);
    }
    furi_record_close(RECORD_STORAGE);
    return found;
}

void theme_get_animation_dir(FuriString* out_dir) {
    FuriString* manifest = furi_string_alloc();
    if(theme_find_asset("manifest.txt", manifest)) {
        /* strip "/manifest.txt" */
        size_t pos = furi_string_search_rchar(manifest, '/');
        furi_string_set_n(out_dir, manifest, 0, pos);
    } else {
        furi_string_set(out_dir, THEME_DEFAULT_ANIMATION_DIR);
    }
    furi_string_free(manifest);
}

/* Read a uint32 key from <pack of asset>/theme.txt; pack_dir is a pack folder */
static uint32_t theme_read_info_u32(const char* pack_dir, const char* key, uint32_t fallback) {
    uint32_t value = fallback;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    FuriString* path = furi_string_alloc_printf("%s/" THEME_INFO_FILE, pack_dir);
    if(flipper_format_file_open_existing(ff, furi_string_get_cstr(path))) {
        uint32_t tmp;
        if(flipper_format_read_uint32(ff, key, &tmp, 1)) value = tmp;
    }
    furi_string_free(path);
    flipper_format_free(ff);
    furi_record_close(RECORD_STORAGE);
    return value;
}

static bool theme_frame_size_valid(const uint8_t* data, size_t size, uint16_t w, uint16_t h) {
    if(size < 1) return false;
    size_t raw = (size_t)((w + 7) / 8) * h;
    if(data[0] == 0x00) return size == raw + 1;
    if(data[0] == 0x01 && size >= 4) {
        size_t comp = data[2] | (data[3] << 8);
        return (size == comp + 4) && (size <= raw + 1);
    }
    return false;
}

static uint8_t* theme_load_frame(Storage* storage, const char* path, uint16_t w, uint16_t h) {
    FileInfo info;
    if(storage_common_stat(storage, path, &info) != FSE_OK) return NULL;
    if(info.size == 0 || info.size > ((size_t)((w + 7) / 8) * h + 1)) {
        FURI_LOG_E(TAG, "Bad size %s", path);
        return NULL;
    }
    uint8_t* data = malloc(info.size);
    File* file = storage_file_alloc(storage);
    bool ok = storage_file_open(file, path, FSAM_READ, FSOM_OPEN_EXISTING) &&
              (storage_file_read(file, data, info.size) == info.size) &&
              theme_frame_size_valid(data, info.size, w, h);
    storage_file_close(file);
    storage_file_free(file);
    if(!ok) {
        FURI_LOG_E(TAG, "Bad frame %s", path);
        free(data);
        data = NULL;
    }
    return data;
}

void theme_icon_free(Icon* icon) {
    if(!icon) return;
    for(uint8_t i = 0; i < icon->frame_count; i++) {
        free((void*)icon->frames[i]);
    }
    free((void*)icon->frames);
    free(icon);
}

Icon* theme_icon_alloc(
    const char* base,
    uint16_t width,
    uint16_t height,
    uint8_t frame_rate,
    uint8_t max_frames) {
    furi_check(base);
    if(!max_frames || !frame_rate) return NULL;

    FuriString* rel = furi_string_alloc_printf("%s_0.bm", base);
    FuriString* path = furi_string_alloc();
    Icon* icon = NULL;

    if(theme_find_asset(furi_string_get_cstr(rel), path)) {
        /* same pack for all frames: "<pack>/<base>_" prefix */
        furi_string_left(path, furi_string_size(path) - strlen("0.bm"));
        FuriString* prefix = furi_string_alloc_set(path);

        Storage* storage = furi_record_open(RECORD_STORAGE);
        const uint8_t** frames = malloc(sizeof(uint8_t*) * max_frames);
        uint8_t count = 0;
        for(; count < max_frames; count++) {
            furi_string_printf(path, "%s%u.bm", furi_string_get_cstr(prefix), count);
            frames[count] = theme_load_frame(storage, furi_string_get_cstr(path), width, height);
            if(!frames[count]) break;
        }
        furi_record_close(RECORD_STORAGE);
        furi_string_free(prefix);

        if(count) {
            icon = malloc(sizeof(Icon));
            FURI_CONST_ASSIGN(icon->width, width);
            FURI_CONST_ASSIGN(icon->height, height);
            FURI_CONST_ASSIGN(icon->frame_count, count);
            FURI_CONST_ASSIGN(icon->frame_rate, frame_rate);
            FURI_CONST_ASSIGN_PTR(icon->frames, frames);
        } else {
            free(frames);
        }
    }

    furi_string_free(path);
    furi_string_free(rel);
    return icon;
}

/* "125 kHz RFID" -> "125_khz_rfid", "Sub-GHz" -> "sub_ghz" */
static void theme_slugify(const char* name, char* out, size_t out_size) {
    size_t n = 0;
    bool sep = false;
    for(const char* p = name; *p && n + 1 < out_size; p++) {
        char c = *p;
        if(c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        bool alnum = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if(alnum) {
            if(sep && n) out[n++] = '_';
            if(n + 1 < out_size) out[n++] = c;
            sep = false;
        } else {
            sep = true;
        }
    }
    out[n] = '\0';
}

ThemeMenuIcons* theme_menu_icons_alloc(void) {
    ThemeChain chain;
    theme_chain_get(&chain);
    if(!chain.len) return NULL;
    ThemeMenuIcons* icons = malloc(sizeof(ThemeMenuIcons));
    icons->count = 0;
    if(theme_menu_icon_cache.mutex) {
        furi_check(
            furi_mutex_acquire(theme_menu_icon_cache.mutex, FuriWaitForever) == FuriStatusOk);
    }
    theme_menu_icon_cache.open_menus++;
    if(theme_menu_icon_cache.mutex) {
        furi_mutex_release(theme_menu_icon_cache.mutex);
    }
    return icons;
}

const Icon*
    theme_menu_icons_get(ThemeMenuIcons* icons, const char* app_name, const Icon* fallback) {
    if(!icons || !app_name || icons->count >= THEME_MENU_ICONS_MAX) return fallback;
    char slug[40];
    theme_slugify(app_name, slug, sizeof(slug));
    if(!slug[0]) return fallback;

    if(theme_menu_icon_cache.mutex) {
        furi_check(
            furi_mutex_acquire(theme_menu_icon_cache.mutex, FuriWaitForever) == FuriStatusOk);
    }

    /* The theme changed. The cached icons may only be freed when nothing points at them: no other
     * open menu (open_menus counts this caller) and none handed out to this one yet. Otherwise a
     * menu item would draw a freed icon. Then the old icons stay until the menu is closed; icons
     * that are not cached yet are not loaded (fallback) so old and new packs never mix. */
    bool stale = false;
    uint32_t generation = theme_get_generation();
    if(theme_menu_icon_cache.generation != generation) {
        if(theme_menu_icon_cache.open_menus <= 1 && icons->count == 0) {
            theme_menu_icon_cache_reset();
            theme_menu_icon_cache.generation = generation;
        } else {
            stale = true;
        }
    }

    Icon* icon = NULL;
    for(uint8_t i = 0; i < theme_menu_icon_cache.count; i++) {
        if(!strcmp(theme_menu_icon_cache.entries[i].slug, slug)) {
            icon = theme_menu_icon_cache.entries[i].icon;
            break;
        }
    }
    if(!icon && !stale && theme_menu_icon_cache.count < THEME_MENU_ICONS_MAX) {
        char base[48];
        snprintf(base, sizeof(base), "icons/%s", slug);
        icon = theme_icon_alloc(base, 14, 14, 4, 8);
        if(icon) {
            if(!theme_menu_icon_cache.entries) {
                theme_menu_icon_cache.entries =
                    malloc(sizeof(ThemeMenuIconEntry) * THEME_MENU_ICONS_MAX);
            }
            ThemeMenuIconEntry* entry =
                &theme_menu_icon_cache.entries[theme_menu_icon_cache.count++];
            strlcpy(entry->slug, slug, sizeof(entry->slug));
            entry->icon = icon;
        }
    }
    if(theme_menu_icon_cache.mutex) {
        furi_mutex_release(theme_menu_icon_cache.mutex);
    }
    if(!icon) return fallback;
    icons->icons[icons->count++] = icon;
    return icon;
}

void theme_menu_icons_free(ThemeMenuIcons* icons) {
    if(!icons) return;
    /* Icons live in theme_menu_icon_cache until the theme generation changes or
     * theme_menu_icons_release_idle() runs while no menu uses them. */
    if(theme_menu_icon_cache.mutex) {
        furi_check(
            furi_mutex_acquire(theme_menu_icon_cache.mutex, FuriWaitForever) == FuriStatusOk);
    }
    if(theme_menu_icon_cache.open_menus) theme_menu_icon_cache.open_menus--;
    if(theme_menu_icon_cache.mutex) {
        furi_mutex_release(theme_menu_icon_cache.mutex);
    }
    free(icons);
}

void theme_menu_icons_release_idle(void) {
    if(!theme_menu_icon_cache.mutex) return;
    /* Never block the caller (loader thread): skip when a menu is loading icons. */
    if(furi_mutex_acquire(theme_menu_icon_cache.mutex, 0) != FuriStatusOk) return;
    if(theme_menu_icon_cache.open_menus == 0) {
        theme_menu_icon_cache_reset();
    }
    furi_mutex_release(theme_menu_icon_cache.mutex);
}

static uint32_t
    theme_asset_pack_u32(const char* first_frame_rel, const char* key, uint32_t fallback) {
    uint32_t value = fallback;
    FuriString* path = furi_string_alloc();
    if(theme_find_asset(first_frame_rel, path)) {
        /* <root>/<id>/<rel> -> <root>/<id> */
        furi_string_left(path, furi_string_size(path) - strlen(first_frame_rel) - 1);
        value = theme_read_info_u32(furi_string_get_cstr(path), key, fallback);
    }
    furi_string_free(path);
    return value;
}

Icon* theme_levelup_icon_alloc(void) {
    uint32_t fps = theme_asset_pack_u32("levelup_0.bm", "Levelup fps", 4);
    if(fps == 0 || fps > 30) fps = 4;
    Icon* icon = theme_icon_alloc("levelup", 128, 64, fps, THEME_LEVELUP_MAX);
    if(icon && icon->frame_count < 2) { /* one_shot_view needs >= 2 frames */
        theme_icon_free(icon);
        icon = NULL;
    }
    return icon;
}

/* Per-level level-up (dolphin-100 packs): levelup<level>_N.bm.
 * level = current level before the upgrade (1: 1->2, 2: 2->3).
 * For 2->3 the max-level celebration levelup3_N.bm is appended, so its last
 * two frames are the loop that runs until Right (one_shot_animation_view).
 * Falls back to levelup_N.bm. */
Icon* theme_levelup_icon_alloc_level(uint8_t level) {
    char base[12];
    char first[20];
    snprintf(base, sizeof(base), "levelup%u", (unsigned)level);
    snprintf(first, sizeof(first), "%s_0.bm", base);
    uint32_t fps = theme_asset_pack_u32(first, "Levelup fps", 4);
    if(fps == 0 || fps > 30) fps = 4;
    Icon* icon = theme_icon_alloc(base, 128, 64, fps, THEME_LEVELUP_MAX);
    if(icon && level == 2 && icon->frame_count < THEME_LEVELUP_MAX) {
        Icon* max =
            theme_icon_alloc("levelup3", 128, 64, fps, THEME_LEVELUP_MAX - icon->frame_count);
        if(max) {
            uint8_t count = icon->frame_count + max->frame_count;
            const uint8_t** frames = malloc(sizeof(uint8_t*) * count);
            for(uint8_t i = 0; i < icon->frame_count; i++) {
                frames[i] = icon->frames[i];
            }
            for(uint8_t i = 0; i < max->frame_count; i++) {
                frames[icon->frame_count + i] = max->frames[i];
            }
            free((void*)icon->frames);
            free((void*)max->frames);
            free(max);
            FURI_CONST_ASSIGN_PTR(icon->frames, frames);
            FURI_CONST_ASSIGN(icon->frame_count, count);
        }
    }
    if(icon && icon->frame_count < 2) { /* one_shot_view needs >= 2 frames */
        theme_icon_free(icon);
        icon = NULL;
    }
    return icon ? icon : theme_levelup_icon_alloc();
}

Icon* theme_passport_icon_alloc(void) {
    return theme_icon_alloc("passport", 128, 64, 1, 1);
}

/* ------------------------------------------------------------------------ */
/* Sounds                                                                    */
/* ------------------------------------------------------------------------ */

void theme_play_sound(ThemeSound sound) {
    /* One playback path: the sound_theme worker owns the speaker. */
    if(sound != ThemeSoundLevelup) return;
    ThemeSettings settings;
    theme_get_settings(&settings);
    if(!settings.sounds) return;
    if(!furi_record_exists(RECORD_SOUND_THEME)) return;
    SoundTheme* instance = furi_record_open(RECORD_SOUND_THEME);
    sound_theme_preview(instance, SoundThemeKindLevelup);
    furi_record_close(RECORD_SOUND_THEME);
}

void theme_service_wake(void) {
    Theme* theme = theme_instance;
    if(!theme) return;
    ThemeMsg msg = {.type = ThemeMsgTypeSoundWake};
    furi_message_queue_put(theme->queue, &msg, 0);
}

void theme_show_boot_preview(void) {
    Theme* theme = theme_instance;
    if(!theme) return;
    ThemeMsg msg = {.type = ThemeMsgTypeBootPreview};
    furi_message_queue_put(theme->queue, &msg, 0);
}

/* Theme picker drives the sound_theme service (boot jingle, app blips).
 * Only runs in the theme service thread; never blocks on a missing record. */
static void theme_sound_sync(void) {
    if(!furi_record_exists(RECORD_SOUND_THEME)) return;

    ThemeSettings settings;
    theme_get_settings(&settings);
    ThemeChain chain;
    theme_chain_get(&chain);

    SoundThemeSettings wanted = {0};
    wanted.theme = (settings.sounds && chain.len) ? 1 : 0;
    wanted.boot = wanted.theme != 0;
    wanted.apps = wanted.theme ? settings.app_sounds : SoundThemeAppsOff;

    SoundTheme* sound_theme = furi_record_open(RECORD_SOUND_THEME);
    SoundThemeSettings current;
    sound_theme_get_settings(sound_theme, &current);
    if(current.theme != wanted.theme || current.boot != wanted.boot ||
       current.apps != wanted.apps) {
        FURI_LOG_I(TAG, "Sound theme -> %u", wanted.theme);
        sound_theme_set_settings(sound_theme, &wanted);
    }
    furi_record_close(RECORD_SOUND_THEME);
}

static void theme_sound_preview_boot(void) {
    ThemeSettings settings;
    theme_get_settings(&settings);
    if(!settings.sounds) return;
    if(!furi_record_exists(RECORD_SOUND_THEME)) return;
    SoundTheme* sound_theme = furi_record_open(RECORD_SOUND_THEME);
    sound_theme_preview(sound_theme, SoundThemeKindBoot);
    furi_record_close(RECORD_SOUND_THEME);
}

/* ------------------------------------------------------------------------ */
/* Boot splash                                                               */
/* ------------------------------------------------------------------------ */

typedef struct {
    Icon* icon;
    uint32_t start_tick;
    volatile bool dismissed;
    ViewPort* view_port;
} ThemeSplash;

static void theme_splash_draw(Canvas* canvas, void* ctx) {
    ThemeSplash* splash = ctx;
    canvas_clear(canvas);
    uint32_t elapsed = furi_get_tick() - splash->start_tick;
    uint32_t frame = (elapsed * splash->icon->frame_rate) / furi_kernel_get_tick_frequency();
    if(frame >= splash->icon->frame_count) frame = splash->icon->frame_count - 1; /* hold last */
    canvas_draw_bitmap(canvas, 0, 0, 128, 64, splash->icon->frames[frame]);

    DateTime dt;
    furi_hal_rtc_get_datetime(&dt);
    FuriString* time_str = furi_string_alloc();
    theme_format_time(time_str, dt.hour, dt.minute);
    canvas_set_font(canvas, FontSecondary);
    uint8_t w = canvas_string_width(canvas, furi_string_get_cstr(time_str));
    uint8_t x = (uint8_t)(128 - w - 2);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, x - 1, 54, w + 3, 10);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_str(canvas, x, 62, furi_string_get_cstr(time_str));
    furi_string_free(time_str);
}

static void theme_splash_input(InputEvent* event, void* ctx) {
    ThemeSplash* splash = ctx;
    if(event->type == InputTypeShort || event->type == InputTypePress) splash->dismissed = true;
}

static void theme_splash_timer(void* ctx) {
    ThemeSplash* splash = ctx;
    view_port_update(splash->view_port);
}

static void theme_boot_splash(bool with_sound) {
    uint32_t fps = theme_asset_pack_u32("boot_0.bm", "Boot fps", 8);
    uint32_t duration = theme_asset_pack_u32("boot_0.bm", "Boot duration", 2200);
    if(fps == 0 || fps > 30) fps = 8;
    if(duration < 300 || duration > 6000) duration = 2200;

    Icon* icon = theme_icon_alloc("boot", 128, 64, fps, THEME_BOOT_FRAMES_MAX);
    if(!icon) {
        if(with_sound) theme_sound_preview_boot();
        return;
    }

    ThemeSplash splash = {.icon = icon, .start_tick = furi_get_tick(), .dismissed = false};
    splash.view_port = view_port_alloc();
    view_port_draw_callback_set(splash.view_port, theme_splash_draw, &splash);
    view_port_input_callback_set(splash.view_port, theme_splash_input, &splash);
    FuriTimer* timer = furi_timer_alloc(theme_splash_timer, FuriTimerTypePeriodic, &splash);

    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, splash.view_port, GuiLayerFullscreen);
    furi_timer_start(timer, furi_kernel_get_tick_frequency() / fps);

    /* at boot the sound_theme service plays the jingle itself */
    if(with_sound) theme_sound_preview_boot();
    while(!splash.dismissed && (furi_get_tick() - splash.start_tick) < duration) {
        /* the boot jingle plays while the splash shows */
        if(theme_sound_instance) sound_theme_service_drain(theme_sound_instance);
        furi_delay_ms(20);
    }

    furi_timer_stop(timer);
    furi_timer_free(timer);
    gui_remove_view_port(gui, splash.view_port);
    view_port_free(splash.view_port);
    furi_record_close(RECORD_GUI);
    theme_icon_free(icon);
}

/* ------------------------------------------------------------------------ */
/* Service                                                                   */
/* ------------------------------------------------------------------------ */

static Theme* theme_alloc(void) {
    Theme* theme = malloc(sizeof(Theme));
    theme->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    if(!theme_menu_icon_cache.mutex) {
        theme_menu_icon_cache.mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    }
    theme->pubsub = furi_pubsub_alloc();
    theme->queue = furi_message_queue_alloc(8, sizeof(ThemeMsg));
    theme_settings_default(&theme->settings);
    theme->settings.theme_id[0] = '\0';
    theme->chain_len = 0;
    theme->generation = 1;
    return theme;
}

static void theme_storage_callback(const void* message, void* context) {
    const StorageEvent* event = message;
    Theme* theme = context;
    if(event->type == StorageEventTypeCardMount || event->type == StorageEventTypeCardUnmount ||
       event->type == StorageEventTypeCardMountError) {
        ThemeMsg msg = {.type = ThemeMsgTypeRecheck};
        furi_message_queue_put(theme->queue, &msg, 0);
    }
}

int32_t theme_srv(void* p) {
    UNUSED(p);
    Theme* theme = theme_alloc();
    theme_instance = theme;
    furi_record_create(RECORD_THEME, theme);

    if(furi_hal_rtc_get_boot_mode() != FuriHalRtcBootModeNormal) {
        FURI_LOG_W(TAG, "Skipping start in special boot mode");
        furi_thread_suspend(furi_thread_get_current_id());
        return 0;
    }

    theme_sound_instance = sound_theme_service_alloc();

    ThemeSettings settings;
    theme_settings_load(&settings);
    furi_check(furi_mutex_acquire(theme->mutex, FuriWaitForever) == FuriStatusOk);
    theme->settings = settings;
    furi_mutex_release(theme->mutex);

    if(settings.theme_id[0]) {
        /* wait for SD card (assets live there) */
        Storage* storage = furi_record_open(RECORD_STORAGE);
        uint32_t waited = 0;
        while(storage_sd_status(storage) != FSE_OK && waited < THEME_SD_WAIT_MS) {
            furi_delay_ms(100);
            waited += 100;
        }
        furi_record_close(RECORD_STORAGE);
    }

    theme_chain_update(theme, true);

    /* PIN entry must win over the boot splash. */
    if(theme->chain_len && settings.boot_screen && !desktop_settings_lock_on_boot()) {
        theme_boot_splash(false);
    }

    Storage* storage = furi_record_open(RECORD_STORAGE);
    furi_pubsub_subscribe(storage_get_pubsub(storage), theme_storage_callback, theme);
    furi_record_close(RECORD_STORAGE);

    sound_theme_service_attach(theme_sound_instance);

    ThemeMsg msg;
    uint32_t last_check = furi_get_tick();
    while(1) {
        sound_theme_service_drain(theme_sound_instance);
        if(furi_message_queue_get(theme->queue, &msg, THEME_RECHECK_MS) == FuriStatusOk) {
            if(msg.type == ThemeMsgTypeSound) {
                theme_play_sound(msg.sound);
            } else if(msg.type == ThemeMsgTypeBootPreview) {
                theme_boot_splash(true);
            } else if(msg.type == ThemeMsgTypeSyncSound) {
                theme_sound_sync();
            } else if(msg.type == ThemeMsgTypeRecheck) {
                theme_chain_update(theme, false);
                last_check = furi_get_tick();
            }
        }
        /* periodic: night / holiday transitions */
        if(furi_get_tick() - last_check >= THEME_RECHECK_MS) {
            theme_chain_update(theme, false);
            last_check = furi_get_tick();
        }
    }

    return 0;
}
