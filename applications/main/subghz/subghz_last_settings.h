#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define SUBGHZ_LAST_SETTING_DEFAULT_FREQUENCY 433920000
#define SUBGHZ_LAST_SETTING_DEFAULT_PRESET    1 /* AM650 */

typedef struct {
    uint32_t frequency;
    uint32_t preset_index;
    bool warning_ack;
    bool tx_unlock; /* region + extended bands + rolling-code TX, default OFF */
} SubGhzLastSettings;


SubGhzLastSettings* subghz_last_settings_alloc(void);
void subghz_last_settings_free(SubGhzLastSettings* instance);
void subghz_last_settings_load(SubGhzLastSettings* instance);
bool subghz_last_settings_save(SubGhzLastSettings* instance);
