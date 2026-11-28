#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    FavoriteAppLeftShort,
    FavoriteAppLeftLong,
    FavoriteAppRightShort,
    FavoriteAppRightLong,
    FavoriteAppUpShort,
    FavoriteAppUpLong,
    FavoriteAppDownShort,
    FavoriteAppDownLong,
    FavoriteAppOkLong,
    FavoriteAppNumber,
} FavoriteAppShortcut;

#define FAVORITE_APP_NUMBER_V13 4

typedef enum {
    DummyAppLeft,
    DummyAppRight,
    DummyAppDown,
    DummyAppOk,
    DummyAppNumber,
} DummyAppShortcut;

typedef struct {
    char name_or_path[128];
} FavoriteApp;

typedef enum {
    BatteryViewOff = 0,
    BatteryViewBar,
    BatteryViewPercent,
    BatteryViewInvertedPercent,
    BatteryViewRetro3,
    BatteryViewRetro5,
    BatteryViewBarPercent,
    BatteryViewCount,
} BatteryView;

typedef struct {
    uint32_t auto_lock_delay_ms;
    uint8_t dummy_mode;
    uint8_t display_clock;
    FavoriteApp favorite_apps[FavoriteAppNumber];
    FavoriteApp dummy_apps[DummyAppNumber];
    uint8_t battery_view;
    uint8_t lock_on_boot;
    uint8_t lockscreen_time;
    uint8_t lockscreen_prompt;
    uint8_t lockscreen_poweroff;
} DesktopSettings;

void desktop_settings_load(DesktopSettings* settings);
bool desktop_settings_try_load(DesktopSettings* settings);
void desktop_settings_save(const DesktopSettings* settings);

/** Load settings on the heap. True when a PIN is set and lock-on-boot is enabled
 * (or the file is missing; default is on). Safe to call from tight service stacks. */
bool desktop_settings_lock_on_boot(void);
/** Load settings on the heap and return the saved battery view (default BarPercent). */
uint8_t desktop_settings_battery_view(void);
