#pragma once
/**
 * Sound-thema service: boot-jingle, app-launch blip (per app-soort) en app-exit sound.
 *
 * - Speelt alles via NotificationSequences -> respecteert automatisch Stealth/Silent
 *   (FuriHalRtcFlagStealthMode) en de volume-instelling van Settings > Notification.
 * - Geen wijzigingen aan notification-service nodig.
 */
#include <furi.h>
#include <stdbool.h>
#include <stdint.h>

#include "sound_theme_sequences.h"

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
} SoundThemeKind;

typedef struct {
    /** 0 = uit; 1..sound_themes_count = sound_themes[theme - 1] */
    uint8_t theme;
    bool boot;
    uint8_t apps; /* SoundThemeAppsMode */
} SoundThemeSettings;

void sound_theme_get_settings(SoundTheme* instance, SoundThemeSettings* settings);

/** Past toe en bewaart naar /int/.sound_theme.settings */
void sound_theme_set_settings(SoundTheme* instance, const SoundThemeSettings* settings);

/** Speelt een geluid van een bepaald thema (ook als thema nu uit staat), voor preview. */
void sound_theme_preview(SoundTheme* instance, uint8_t theme, SoundThemeKind kind);

#ifdef __cplusplus
}
#endif
