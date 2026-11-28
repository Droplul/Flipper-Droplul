#pragma once
/**
 * Sound-theme service: boot jingle, app-launch/exit blips and previews.
 *
 * Sounds load from the active theme pack on SD (`sounds.txt`), not from
 * flash tables. Playback runs on the theme service thread and uses furi_hal_speaker, so the
 * notification thread is never blocked. Stealth mode and Notification volume
 * are honoured. Public SDK is unchanged: loader hooks are a private symbol.
 */
#include <furi.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RECORD_SOUND_THEME "sound_theme"

typedef struct SoundTheme SoundTheme;

typedef enum {
    SoundThemeAppsOff,
    SoundThemeAppsLaunch,
    SoundThemeAppsLaunchAndExit,
    SoundThemeAppsModeCount,
} SoundThemeAppsMode;

typedef enum {
    SoundThemeKindBoot,
    SoundThemeKindLaunch,
    SoundThemeKindExit,
    SoundThemeKindLevelup,
} SoundThemeKind;

typedef struct {
    /** 0 = off; any non-zero value enables SD-pack sounds via the theme engine */
    uint8_t theme;
    bool boot;
    uint8_t apps; /* SoundThemeAppsMode */
} SoundThemeSettings;

void sound_theme_get_settings(SoundTheme* instance, SoundThemeSettings* settings);

/** Apply and store to /int/.sound_theme.settings */
void sound_theme_set_settings(SoundTheme* instance, const SoundThemeSettings* settings);

/** Play a sound from the active pack (also works when the theme is currently off). */
void sound_theme_preview(SoundTheme* instance, SoundThemeKind kind);

/** Private loader hook: do not add to loader.h (keeps API 88.2). */
void sound_theme_on_app_started(const char* application_name);

/* ---- owned by the theme service thread (theme_srv): the sound theme has no thread ---- */
/** Create the instance and the record. Does not block on other services. */
SoundTheme* sound_theme_service_alloc(void);
/** Hook the loader events (blocks until the loader service exists). */
void sound_theme_service_attach(SoundTheme* instance);
/** Play the queued sounds (blocking while they sound). */
void sound_theme_service_drain(SoundTheme* instance);

#ifdef __cplusplus
}
#endif
