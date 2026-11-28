/**
 * @file theme.h
 * Theme engine: per-theme animation set, boot screen, main-menu icons,
 * passport background, level-up animation and sounds, loaded from
 * /ext/dolphin_themes/<id>/. Data driven: any number of packs, no recompile.
 *
 * All functions are safe to call before the theme service started or when it
 * is not running: they then behave like stock firmware (Off).
 */
#pragma once

#include <furi.h>
#include <gui/icon.h>
#include <storage/storage.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_THEME "theme"

#define THEME_ROOT_DIR              EXT_PATH("dolphin_themes")
#define THEME_DEFAULT_ANIMATION_DIR EXT_PATH("dolphin")
#define THEME_SETTINGS_PATH         INT_PATH(".theme.settings")
#define THEME_INFO_FILE             "theme.txt"
#define THEME_SOUNDS_FILE           "sounds.txt"
#define THEME_NIGHT_ID              "night"
#define THEME_ID_SIZE               32
#define THEME_CHAIN_MAX             3

typedef struct Theme Theme;

typedef struct {
    char theme_id[THEME_ID_SIZE]; /**< folder name in THEME_ROOT_DIR, "" = Off (stock) */
    bool holidays; /**< auto holiday packs (RTC date) */
    bool night; /**< auto night pack (internal 23:00-07:00, display follows locale) */
    bool sounds; /**< boot jingle (sound_theme service) + level-up sound */
    bool boot_screen; /**< themed boot splash */
    uint8_t app_sounds; /**< SoundThemeAppsMode: 0 off, 1 launch, 2 launch+exit */
} ThemeSettings;

typedef enum {
    ThemeEventChanged, /**< active packs changed: re-select animation */
} ThemeEvent;

/* Boot jingle and app-launch/exit blips are played by the sound_theme service
 * (flipper-sounds patch); the theme engine drives its settings. */
typedef enum {
    ThemeSoundLevelup,
    ThemeSoundCount,
} ThemeSound;

/** Opaque set of themed main-menu icons, owned by the menu that uses them */
typedef struct ThemeMenuIcons ThemeMenuIcons;

/* ---- settings ---- */
void theme_settings_load(ThemeSettings* settings);
bool theme_settings_save(const ThemeSettings* settings);
void theme_get_settings(ThemeSettings* settings);
/** Apply immediately (rebuild active pack chain, notify desktop). Does not save. */
void theme_set_settings(const ThemeSettings* settings);

/* ---- state ---- */
FuriPubSub* theme_get_pubsub(Theme* theme);
/** Increments whenever the active pack chain changes (settings, night, holiday) */
uint32_t theme_get_generation(void);
/** Human readable active chain, e.g. "xmas > matrix" or "Off" */
void theme_get_active_description(FuriString* out);

/* ---- assets ---- */
/** Directory with manifest.txt for the dolphin animations (default /ext/dolphin) */
void theme_get_animation_dir(FuriString* out_dir);
/** Find relative asset (e.g. "passport_0.bm") in the active chain. */
bool theme_find_asset(const char* relative_path, FuriString* out_path);
/** Find the first pack in the active chain whose sounds.txt has `key`. */
bool theme_find_sound_key(const char* key, FuriString* out_path);

/** Load "<base>_0.bm", "<base>_1.bm"... (max_frames) from the active chain.
 * @return Icon (free with theme_icon_free) or NULL when not themed */
Icon* theme_icon_alloc(
    const char* base,
    uint16_t width,
    uint16_t height,
    uint8_t frame_rate,
    uint8_t max_frames);
void theme_icon_free(Icon* icon);

ThemeMenuIcons* theme_menu_icons_alloc(void);
/** @return themed icon for menu entry `app_name` (14x14), or `fallback` */
const Icon*
    theme_menu_icons_get(ThemeMenuIcons* icons, const char* app_name, const Icon* fallback);
void theme_menu_icons_free(ThemeMenuIcons* icons);
/** Free the cached menu icons (heap) when no main menu is open. Cheap, never blocks.
 * Called when an app starts so the icons do not occupy RAM while it runs; the next
 * menu open reloads them from the pack. */
void theme_menu_icons_release_idle(void);

/** Level-up one-shot animation (128x64, >= 2 frames) or NULL */
Icon* theme_levelup_icon_alloc(void);
/** Level-up for a given current level (levelup<level>_N.bm; level 2 also appends levelup3). Falls back to theme_levelup_icon_alloc(). */
Icon* theme_levelup_icon_alloc_level(uint8_t level);
/** Passport background 128x64 or NULL */
Icon* theme_passport_icon_alloc(void);

/* ---- time display (follows Settings locale 12h/24h; night math stays 24h) ---- */
#define THEME_NIGHT_START_HOUR 23
#define THEME_NIGHT_END_HOUR   7
void theme_format_time(FuriString* out, uint8_t hour, uint8_t minute);
void theme_format_night_window(FuriString* out);

/* ---- sounds & splash (async, handled by the theme service thread) ---- */
void theme_play_sound(ThemeSound sound);
void theme_show_boot_preview(void);
/** Wake the theme service thread: the sound theme has queued a sound for it to play. */
void theme_service_wake(void);

#ifdef __cplusplus
}
#endif
