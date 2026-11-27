#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Update the status-bar battery style. Not part of the public SDK. */
void power_apply_battery_view(uint8_t battery_view);

#ifdef __cplusplus
}
#endif
