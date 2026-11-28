#pragma once

#include <stdbool.h>

#define RECORD_DROPLUL_RADIO "droplul_radio"

/* Shared live flag (firmware + in-tree Sub-GHz FAP). Default is OFF.
 * The /int/.droplul_tx_unlock file is the only persisted source. */
typedef struct {
    bool tx_unlock;
} DroplulRadio;

extern DroplulRadio droplul_radio_state;

/* Direct HAL-safe read/write of the live flag (same object as the record). */
bool droplul_radio_unlock(void);
void droplul_radio_unlock_set(bool enabled);
