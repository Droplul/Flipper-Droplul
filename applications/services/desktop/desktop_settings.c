#include "desktop_settings.h"
#include "desktop_settings_filename.h"

#include <saved_struct.h>
#include <storage/storage.h>
#include <string.h>
#include "helpers/pin_code.h"

#define TAG "DesktopSettings"

#define DESKTOP_SETTINGS_VER_10 (10)
#define DESKTOP_SETTINGS_VER_11 (11)
#define DESKTOP_SETTINGS_VER_12 (12)
#define DESKTOP_SETTINGS_VER_13 (13)
#define DESKTOP_SETTINGS_VER    (14)

#define DESKTOP_SETTINGS_PATH  INT_PATH(DESKTOP_SETTINGS_FILE_NAME)
#define DESKTOP_SETTINGS_MAGIC (0x17)

typedef struct {
    uint32_t auto_lock_delay_ms;
    uint8_t dummy_mode;
    uint8_t display_clock;
    FavoriteApp favorite_apps[FAVORITE_APP_NUMBER_V13];
    FavoriteApp dummy_apps[DummyAppNumber];
} DesktopSettingsV11;

typedef struct {
    uint32_t auto_lock_delay_ms;
    uint8_t dummy_mode;
    uint8_t display_clock;
    FavoriteApp favorite_apps[FAVORITE_APP_NUMBER_V13];
    FavoriteApp dummy_apps[DummyAppNumber];
    uint8_t battery_view;
} DesktopSettingsV12;

typedef struct {
    uint32_t auto_lock_delay_ms;
    uint8_t dummy_mode;
    uint8_t display_clock;
    FavoriteApp favorite_apps[FAVORITE_APP_NUMBER_V13];
    FavoriteApp dummy_apps[DummyAppNumber];
    uint8_t battery_view;
    uint8_t lock_on_boot;
    uint8_t lockscreen_time;
    uint8_t lockscreen_prompt;
    uint8_t lockscreen_poweroff;
} DesktopSettingsV13;

typedef struct {
    uint8_t reserved[11];
    DesktopSettingsV11 settings;
} DesktopSettingsV10;

// Actual size of DesktopSettings v10 (OFW 1.5.1 layout)
static_assert(sizeof(DesktopSettingsV10) == 1044);
static_assert(sizeof(DesktopSettingsV11) == 1032);
static_assert(sizeof(DesktopSettingsV12) == 1032);

bool desktop_settings_try_load(DesktopSettings* settings) {
    furi_assert(settings);

    bool success = false;

    do {
        uint8_t version;
        if(!saved_struct_get_metadata(DESKTOP_SETTINGS_PATH, NULL, &version, NULL)) break;

        if(version == DESKTOP_SETTINGS_VER) {
            success = saved_struct_load(
                DESKTOP_SETTINGS_PATH,
                settings,
                sizeof(DesktopSettings),
                DESKTOP_SETTINGS_MAGIC,
                DESKTOP_SETTINGS_VER);

        } else if(version == DESKTOP_SETTINGS_VER_13) {
            DesktopSettingsV13* settings_v13 = malloc(sizeof(DesktopSettingsV13));

            success = saved_struct_load(
                DESKTOP_SETTINGS_PATH,
                settings_v13,
                sizeof(DesktopSettingsV13),
                DESKTOP_SETTINGS_MAGIC,
                DESKTOP_SETTINGS_VER_13);

            if(success) {
                memset(settings, 0, sizeof(DesktopSettings));
                settings->auto_lock_delay_ms = settings_v13->auto_lock_delay_ms;
                settings->dummy_mode = settings_v13->dummy_mode;
                settings->display_clock = settings_v13->display_clock;
                memcpy(
                    settings->favorite_apps,
                    settings_v13->favorite_apps,
                    sizeof(settings_v13->favorite_apps));
                memcpy(
                    settings->dummy_apps, settings_v13->dummy_apps, sizeof(settings->dummy_apps));
                settings->battery_view = settings_v13->battery_view;
                settings->lock_on_boot = settings_v13->lock_on_boot;
                settings->lockscreen_time = settings_v13->lockscreen_time;
                settings->lockscreen_prompt = settings_v13->lockscreen_prompt;
                settings->lockscreen_poweroff = settings_v13->lockscreen_poweroff;
            }

            free(settings_v13);

        } else if(version == DESKTOP_SETTINGS_VER_12) {
            DesktopSettingsV12* settings_v12 = malloc(sizeof(DesktopSettingsV12));

            success = saved_struct_load(
                DESKTOP_SETTINGS_PATH,
                settings_v12,
                sizeof(DesktopSettingsV12),
                DESKTOP_SETTINGS_MAGIC,
                DESKTOP_SETTINGS_VER_12);

            if(success) {
                memset(settings, 0, sizeof(DesktopSettings));
                settings->auto_lock_delay_ms = settings_v12->auto_lock_delay_ms;
                settings->dummy_mode = settings_v12->dummy_mode;
                settings->display_clock = settings_v12->display_clock;
                memcpy(
                    settings->favorite_apps,
                    settings_v12->favorite_apps,
                    sizeof(settings_v12->favorite_apps));
                memcpy(
                    settings->dummy_apps, settings_v12->dummy_apps, sizeof(settings->dummy_apps));
                settings->battery_view = settings_v12->battery_view;
                settings->lock_on_boot = 1;
                settings->lockscreen_time = 1;
                settings->lockscreen_prompt = 1;
                settings->lockscreen_poweroff = 0;
            }

            free(settings_v12);

        } else if(version == DESKTOP_SETTINGS_VER_11) {
            DesktopSettingsV11* settings_v11 = malloc(sizeof(DesktopSettingsV11));

            success = saved_struct_load(
                DESKTOP_SETTINGS_PATH,
                settings_v11,
                sizeof(DesktopSettingsV11),
                DESKTOP_SETTINGS_MAGIC,
                DESKTOP_SETTINGS_VER_11);

            if(success) {
                memset(settings, 0, sizeof(DesktopSettings));
                settings->auto_lock_delay_ms = settings_v11->auto_lock_delay_ms;
                settings->dummy_mode = settings_v11->dummy_mode;
                settings->display_clock = settings_v11->display_clock;
                memcpy(
                    settings->favorite_apps,
                    settings_v11->favorite_apps,
                    sizeof(settings_v11->favorite_apps));
                memcpy(
                    settings->dummy_apps, settings_v11->dummy_apps, sizeof(settings->dummy_apps));
                settings->battery_view = BatteryViewBarPercent;
                settings->lock_on_boot = 1;
                settings->lockscreen_time = 1;
                settings->lockscreen_prompt = 1;
                settings->lockscreen_poweroff = 0;
            }

            free(settings_v11);
        } else if(version == DESKTOP_SETTINGS_VER_10) {
            DesktopSettingsV10* settings_v10 = malloc(sizeof(DesktopSettingsV10));

            success = saved_struct_load(
                DESKTOP_SETTINGS_PATH,
                settings_v10,
                sizeof(DesktopSettingsV10),
                DESKTOP_SETTINGS_MAGIC,
                DESKTOP_SETTINGS_VER_10);

            if(success) {
                memset(settings, 0, sizeof(DesktopSettings));
                settings->auto_lock_delay_ms = settings_v10->settings.auto_lock_delay_ms;
                settings->dummy_mode = settings_v10->settings.dummy_mode;
                settings->display_clock = settings_v10->settings.display_clock;
                memcpy(
                    settings->favorite_apps,
                    settings_v10->settings.favorite_apps,
                    sizeof(settings_v10->settings.favorite_apps));
                memcpy(
                    settings->dummy_apps,
                    settings_v10->settings.dummy_apps,
                    sizeof(settings->dummy_apps));
                settings->battery_view = BatteryViewBarPercent;
                settings->lock_on_boot = 1;
                settings->lockscreen_time = 1;
                settings->lockscreen_prompt = 1;
                settings->lockscreen_poweroff = 0;
            }

            free(settings_v10);
        }

    } while(false);

    return success;
}

void desktop_settings_load(DesktopSettings* settings) {
    furi_assert(settings);

    if(!desktop_settings_try_load(settings)) {
        FURI_LOG_W(TAG, "Failed to load file, using defaults");
        memset(settings, 0, sizeof(DesktopSettings));
        settings->battery_view = BatteryViewBarPercent;
        settings->lock_on_boot = 1;
        settings->lockscreen_time = 1;
        settings->lockscreen_prompt = 1;
        settings->lockscreen_poweroff = 0;
        desktop_settings_save(settings);
    }
}

void desktop_settings_save(const DesktopSettings* settings) {
    furi_assert(settings);

    const bool success = saved_struct_save(
        DESKTOP_SETTINGS_PATH,
        settings,
        sizeof(DesktopSettings),
        DESKTOP_SETTINGS_MAGIC,
        DESKTOP_SETTINGS_VER);

    if(!success) {
        FURI_LOG_E(TAG, "Failed to save file");
    }
}

bool desktop_settings_lock_on_boot(void) {
    if(!desktop_pin_code_is_set()) {
        return false;
    }

    DesktopSettings* settings = malloc(sizeof(DesktopSettings));
    if(!settings) {
        return true;
    }

    bool lock_on_boot = true;
    if(desktop_settings_try_load(settings)) {
        lock_on_boot = settings->lock_on_boot;
    }
    free(settings);
    return lock_on_boot;
}

uint8_t desktop_settings_battery_view(void) {
    uint8_t view = BatteryViewBarPercent;
    DesktopSettings* settings = malloc(sizeof(DesktopSettings));
    if(!settings) {
        return view;
    }

    if(desktop_settings_try_load(settings) && settings->battery_view < BatteryViewCount) {
        view = settings->battery_view;
    }
    free(settings);
    return view;
}
