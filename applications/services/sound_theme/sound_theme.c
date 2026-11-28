#include "sound_theme.h"

#include <furi_hal.h>
#include <loader/loader.h>
#include <notification/notification_app.h>
#include <storage/storage.h>
#include <saved_struct.h>

#include <string.h>
#include <strings.h>

#define TAG "SoundTheme"

#define SOUND_THEME_SETTINGS_FILE_NAME ".sound_theme.settings"
#define SOUND_THEME_SETTINGS_PATH      INT_PATH(SOUND_THEME_SETTINGS_FILE_NAME)
#define SOUND_THEME_SETTINGS_MAGIC     (0x57)
#define SOUND_THEME_SETTINGS_VER       (1)

struct SoundTheme {
    FuriMutex* mutex;
    SoundThemeSettings settings;
    NotificationApp* notification;
};

/* ---------------------------------------------------------------- settings */

static void sound_theme_settings_default(SoundThemeSettings* settings) {
    settings->theme = 1; /* generic */
    settings->boot = true;
    settings->apps = SoundThemeAppsLaunch;
}

static void sound_theme_settings_load(SoundThemeSettings* settings) {
    if(!saved_struct_load(
           SOUND_THEME_SETTINGS_PATH,
           settings,
           sizeof(SoundThemeSettings),
           SOUND_THEME_SETTINGS_MAGIC,
           SOUND_THEME_SETTINGS_VER)) {
        FURI_LOG_W(TAG, "Load failed, using defaults");
        sound_theme_settings_default(settings);
    }
    /* thema's kunnen verdwijnen na een firmware-update: veilig terugvallen */
    if(settings->theme > sound_themes_count) settings->theme = 1;
    if(settings->apps >= SoundThemeAppsModeCount) settings->apps = SoundThemeAppsLaunch;
}

void sound_theme_get_settings(SoundTheme* instance, SoundThemeSettings* settings) {
    furi_check(instance);
    furi_check(settings);
    furi_check(furi_mutex_acquire(instance->mutex, FuriWaitForever) == FuriStatusOk);
    *settings = instance->settings;
    furi_check(furi_mutex_release(instance->mutex) == FuriStatusOk);
}

void sound_theme_set_settings(SoundTheme* instance, const SoundThemeSettings* settings) {
    furi_check(instance);
    furi_check(settings);
    furi_check(furi_mutex_acquire(instance->mutex, FuriWaitForever) == FuriStatusOk);
    instance->settings = *settings;
    furi_check(furi_mutex_release(instance->mutex) == FuriStatusOk);
    if(!saved_struct_save(
           SOUND_THEME_SETTINGS_PATH,
           settings,
           sizeof(SoundThemeSettings),
           SOUND_THEME_SETTINGS_MAGIC,
           SOUND_THEME_SETTINGS_VER)) {
        FURI_LOG_E(TAG, "Save failed");
    }
}

/* ---------------------------------------------------------------- playback */

/** Stealth mode of volume 0 -> niets inplannen, zodat de notification-thread
 *  niet voor niets seconden met delays bezig is. (Notification zelf checkt dit ook.) */
static bool sound_theme_is_audible(SoundTheme* instance) {
    if(furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode)) return false;
    if(instance->notification->settings.speaker_volume <= 0.0f) return false;
    return true;
}

static void sound_theme_play(SoundTheme* instance, const NotificationSequence* sequence) {
    if(!sequence || !sound_theme_is_audible(instance)) return;
    /* niet-blokkerend: komt in de queue van de notification service */
    notification_message(instance->notification, sequence);
}

/* Koppelt een loader-naam (appid, weergavenaam, of fap-pad) aan een app-soort. */
typedef struct {
    const char* key; /* substring, hoofdletterongevoelig */
    SoundThemeApp app;
} SoundThemeAppMatch;

static const SoundThemeAppMatch sound_theme_app_matches[] = {
    {"subghz", SoundThemeAppSubGhz},
    {"sub-ghz", SoundThemeAppSubGhz},
    {"nfc", SoundThemeAppNfc},
    {"125 khz", SoundThemeAppRfid},
    {"lfrfid", SoundThemeAppRfid},
    {"rfid", SoundThemeAppRfid},
    {"infrared", SoundThemeAppInfrared},
    {"ibutton", SoundThemeAppIbutton},
    {"bad_usb", SoundThemeAppBadUsb},
    {"bad usb", SoundThemeAppBadUsb},
    {"/usb/", SoundThemeAppBadUsb},
    {"gpio", SoundThemeAppGpio},
    {"u2f", SoundThemeAppU2F},
};

static bool sound_theme_app_lookup(const char* name, SoundThemeApp* app) {
    if(!name) return false;
    for(size_t i = 0; i < COUNT_OF(sound_theme_app_matches); i++) {
        if(strcasestr(name, sound_theme_app_matches[i].key)) {
            *app = sound_theme_app_matches[i].app;
            return true;
        }
    }
    return false;
}

void sound_theme_preview(SoundTheme* instance, uint8_t theme, SoundThemeKind kind) {
    furi_check(instance);
    if(theme == 0 || theme > sound_themes_count) return;
    const SoundThemeSet* set = &sound_themes[theme - 1];
    switch(kind) {
    case SoundThemeKindBoot:
        sound_theme_play(instance, set->boot);
        break;
    case SoundThemeKindLaunch:
        sound_theme_play(instance, set->launch);
        break;
    case SoundThemeKindExit:
        sound_theme_play(instance, set->exit);
        break;
    }
}

static void sound_theme_loader_callback(const void* message, void* context) {
    SoundTheme* instance = context;
    const LoaderEvent* event = message;

    SoundThemeSettings settings;
    sound_theme_get_settings(instance, &settings);
    if(settings.theme == 0 || settings.apps == SoundThemeAppsOff) return;
    const SoundThemeSet* set = &sound_themes[settings.theme - 1];

    if(event->type == LoaderEventTypeApplicationStarted) {
        SoundThemeApp app;
        if(sound_theme_app_lookup(event->application_name, &app)) {
            sound_theme_play(instance, set->app[app]);
        } else {
            sound_theme_play(instance, set->launch);
        }
    } else if(event->type == LoaderEventTypeApplicationStopped) {
        if(settings.apps == SoundThemeAppsLaunchAndExit) {
            sound_theme_play(instance, set->exit);
        }
    }
}

/* ---------------------------------------------------------------- service */

int32_t sound_theme_srv(void* p) {
    UNUSED(p);

    /* DFU / recovery / update-modes: geen geluid */
    if(furi_hal_rtc_get_boot_mode() != FuriHalRtcBootModeNormal) {
        furi_thread_suspend(furi_thread_get_current_id());
        return 0;
    }

    SoundTheme* instance = malloc(sizeof(SoundTheme));
    instance->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    sound_theme_settings_load(&instance->settings);
    instance->notification = furi_record_open(RECORD_NOTIFICATION);
    furi_record_create(RECORD_SOUND_THEME, instance);

    /* 1) boot-jingle */
    if(instance->settings.theme != 0 && instance->settings.boot) {
        sound_theme_preview(instance, instance->settings.theme, SoundThemeKindBoot);
    }

    /* 2) app launch / exit via de loader pubsub */
    Loader* loader = furi_record_open(RECORD_LOADER);
    furi_pubsub_subscribe(loader_get_pubsub(loader), sound_theme_loader_callback, instance);
    furi_record_close(RECORD_LOADER);

    /* service-threads mogen niet returnen (zelfde patroon als desktop_srv) */
    furi_thread_suspend(furi_thread_get_current_id());
    return 0;
}
