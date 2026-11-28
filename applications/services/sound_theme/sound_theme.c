#include "sound_theme.h"

#include <furi_hal.h>
#include <desktop/desktop_settings.h>
#include <notification/notification_app.h>
#include <storage/storage.h>
#include <saved_struct.h>
#include <flipper_format/flipper_format.h>
#include <theme/theme.h>
#include <theme/theme_logic.h>
#include <loader/loader.h>

#include <string.h>
#include <strings.h>

#define TAG "SoundTheme"

#define SOUND_THEME_SETTINGS_FILE_NAME ".sound_theme.settings"
#define SOUND_THEME_SETTINGS_PATH      INT_PATH(SOUND_THEME_SETTINGS_FILE_NAME)
#define SOUND_THEME_SETTINGS_MAGIC     (0x57)
#define SOUND_THEME_SETTINGS_VER       (1)
#define SOUND_THEME_NOTES_MAX          48
#define SOUND_THEME_TOTAL_MS_MAX       3000

typedef enum {
    SoundThemeMsgPreview,
    SoundThemeMsgLaunch,
    SoundThemeMsgExit,
    SoundThemeMsgBoot,
} SoundThemeMsgType;

typedef struct {
    SoundThemeMsgType type;
    char app_name[64];
} SoundThemeMsg;

struct SoundTheme {
    FuriMutex* mutex;
    SoundThemeSettings settings;
    NotificationApp* notification;
    FuriMessageQueue* queue;
    uint32_t notes[SOUND_THEME_NOTES_MAX * 2];
};

static SoundTheme* sound_theme_instance = NULL;

static const char* sound_theme_kind_key(SoundThemeKind kind) {
    switch(kind) {
    case SoundThemeKindBoot:
        return "Boot";
    case SoundThemeKindLaunch:
        return "Launch";
    case SoundThemeKindExit:
        return "Exit";
    case SoundThemeKindLevelup:
        return "Levelup";
    default:
        return "Launch";
    }
}

static void sound_theme_settings_default(SoundThemeSettings* settings) {
    settings->theme = 0;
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

static bool sound_theme_is_audible(SoundTheme* instance) {
    if(furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode)) return false;
    if(instance->notification->settings.speaker_volume <= 0.0f) return false;
    return true;
}

typedef struct {
    const char* key;
    const char* alt;
} SoundThemeAppKey;

static const SoundThemeAppKey sound_theme_app_keys[] = {
    {"subghz", "Subghz"},
    {"sub-ghz", "Subghz"},
    {"nfc", "Nfc"},
    {"125 khz", "Rfid"},
    {"lfrfid", "Rfid"},
    {"rfid", "Rfid"},
    {"infrared", "Infrared"},
    {"ibutton", "Ibutton"},
    {"bad_usb", "Badusb"},
    {"bad usb", "Badusb"},
    {"/usb/", "Badusb"},
    {"gpio", "Gpio"},
    {"u2f", "U2F"},
};

static const char* sound_theme_key_for_app(const char* name) {
    if(!name) return "Launch";
    for(size_t i = 0; i < COUNT_OF(sound_theme_app_keys); i++) {
        if(strcasestr(name, sound_theme_app_keys[i].key)) {
            return sound_theme_app_keys[i].alt;
        }
    }
    return "Launch";
}

static bool sound_theme_load_notes(const char* key, uint32_t* values, size_t* count_out) {
    FuriString* path = furi_string_alloc();
    bool ok = false;
    if(!theme_find_sound_key(key, path)) {
        furi_string_free(path);
        return false;
    }

    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    uint32_t count = 0;
    do {
        if(!flipper_format_file_open_existing(ff, furi_string_get_cstr(path))) break;
        if(!flipper_format_get_value_count(ff, key, &count)) break;
        count = theme_logic_sound_clamp_count(count, SOUND_THEME_NOTES_MAX);
        if(count == 0) break;
        if(!flipper_format_read_uint32(ff, key, values, count)) break;
        *count_out = count;
        ok = true;
    } while(0);
    flipper_format_free(ff);
    furi_record_close(RECORD_STORAGE);
    furi_string_free(path);
    return ok;
}

/* Short compiled fallback so a missing or corrupt sounds.txt still clicks. */
static const uint32_t sound_theme_fallback_boot[] = {523, 80, 659, 80, 784, 160};
static const uint32_t sound_theme_fallback_blip[] = {784, 70};

static void sound_theme_play_notes(SoundTheme* instance, const uint32_t* values, size_t count) {
    if(!values || count < 2 || !sound_theme_is_audible(instance)) return;
    float vol = instance->notification->settings.speaker_volume;
    if(!furi_hal_speaker_acquire(50)) return;
    uint32_t remaining_ms = SOUND_THEME_TOTAL_MS_MAX;
    for(size_t i = 0; i + 1 < count && remaining_ms > 0; i += 2) {
        uint32_t hz = values[i];
        uint32_t ms = values[i + 1];
        if(ms > 2000) ms = 2000;
        if(ms > remaining_ms) ms = remaining_ms;
        if(hz >= 20 && hz <= 12000) {
            furi_hal_speaker_start((float)hz, vol);
        } else {
            furi_hal_speaker_stop();
        }
        furi_delay_ms(ms);
        remaining_ms -= ms;
    }
    furi_hal_speaker_stop();
    furi_hal_speaker_release();
}

static void
    sound_theme_play_key(SoundTheme* instance, const char* key, const uint32_t* fb, size_t fb_n) {
    size_t count = 0;
    if(sound_theme_load_notes(key, instance->notes, &count)) {
        sound_theme_play_notes(instance, instance->notes, count);
    } else if(fb && fb_n) {
        sound_theme_play_notes(instance, fb, fb_n);
    }
}

/* Plays everything queued so far. Runs on the theme service thread (see theme_srv): the sound
 * theme has no thread, and so no second stack, of its own. */
void sound_theme_service_drain(SoundTheme* instance) {
    furi_check(instance);
    SoundThemeMsg msg;
    while(furi_message_queue_get(instance->queue, &msg, 0) == FuriStatusOk) {
        if(!instance->notification) {
            instance->notification = furi_record_open(RECORD_NOTIFICATION);
        }
        SoundThemeSettings settings;
        sound_theme_get_settings(instance, &settings);
        if(msg.type == SoundThemeMsgBoot) {
            if(settings.theme && settings.boot) {
                sound_theme_play_key(
                    instance,
                    "Boot",
                    sound_theme_fallback_boot,
                    COUNT_OF(sound_theme_fallback_boot));
            }
        } else if(msg.type == SoundThemeMsgPreview) {
            sound_theme_play_key(
                instance,
                sound_theme_kind_key((SoundThemeKind)msg.app_name[0]),
                sound_theme_fallback_blip,
                COUNT_OF(sound_theme_fallback_blip));
        } else if(msg.type == SoundThemeMsgLaunch) {
            if(settings.theme && settings.apps != SoundThemeAppsOff) {
                const char* key = sound_theme_key_for_app(msg.app_name);
                size_t count = 0;
                if(sound_theme_load_notes(key, instance->notes, &count) ||
                   (strcmp(key, "Launch") != 0 &&
                    sound_theme_load_notes("Launch", instance->notes, &count))) {
                    sound_theme_play_notes(instance, instance->notes, count);
                } else {
                    sound_theme_play_notes(
                        instance, sound_theme_fallback_blip, COUNT_OF(sound_theme_fallback_blip));
                }
            }
        } else if(msg.type == SoundThemeMsgExit) {
            if(settings.theme && settings.apps == SoundThemeAppsLaunchAndExit) {
                sound_theme_play_key(
                    instance,
                    "Exit",
                    sound_theme_fallback_blip,
                    COUNT_OF(sound_theme_fallback_blip));
            }
        }
    }
}

static void sound_theme_post(SoundTheme* instance, SoundThemeMsgType type, const char* name) {
    if(!instance || !instance->queue) return;
    SoundThemeMsg msg = {.type = type, .app_name = {0}};
    if(name) strlcpy(msg.app_name, name, sizeof(msg.app_name));
    furi_message_queue_put(instance->queue, &msg, 0);
    theme_service_wake();
}

void sound_theme_preview(SoundTheme* instance, SoundThemeKind kind) {
    furi_check(instance);
    SoundThemeMsg msg = {.type = SoundThemeMsgPreview, .app_name = {0}};
    msg.app_name[0] = (char)kind;
    furi_message_queue_put(instance->queue, &msg, 0);
    theme_service_wake();
}

void sound_theme_on_app_started(const char* application_name) {
    if(!sound_theme_instance) return;
    sound_theme_post(sound_theme_instance, SoundThemeMsgLaunch, application_name);
}

static void sound_theme_loader_callback(const void* message, void* context) {
    SoundTheme* instance = context;
    const LoaderEvent* event = message;
    /* LoaderEvent stays stock (API 88.2). Exit sounds use ApplicationStopped. */
    if(event->type == LoaderEventTypeApplicationStopped) {
        sound_theme_post(instance, SoundThemeMsgExit, NULL);
    } else if(event->type == LoaderEventTypeApplicationBeforeLoad) {
        /* Give the themed main-menu icons back to the heap while an app runs. */
        theme_menu_icons_release_idle();
    }
}

/* No thread of its own: theme_srv creates and runs the sound theme. */
void sound_theme_on_system_start(void) {
}

SoundTheme* sound_theme_service_alloc(void) {
    SoundTheme* instance = malloc(sizeof(SoundTheme));
    memset(instance, 0, sizeof(SoundTheme));
    instance->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    instance->queue = furi_message_queue_alloc(4, sizeof(SoundThemeMsg));
    sound_theme_settings_load(&instance->settings);
    sound_theme_instance = instance;
    furi_record_create(RECORD_SOUND_THEME, instance);

    /* Skip the boot jingle when the PIN lock will be shown first. */
    if(instance->settings.theme != 0 && instance->settings.boot &&
       !desktop_settings_lock_on_boot()) {
        sound_theme_post(instance, SoundThemeMsgBoot, NULL);
    }
    return instance;
}

void sound_theme_service_attach(SoundTheme* instance) {
    furi_check(instance);
    Loader* loader = furi_record_open(RECORD_LOADER);
    furi_pubsub_subscribe(loader_get_pubsub(loader), sound_theme_loader_callback, instance);
    furi_record_close(RECORD_LOADER);
}
