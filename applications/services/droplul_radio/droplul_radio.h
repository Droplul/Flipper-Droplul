#pragma once

#include <furi.h>

#define RECORD_DROPLUL_RADIO      "droplul_radio"
#define DROPLUL_RADIO_UNLOCK_PATH INT_PATH(".droplul_tx_unlock")

/* Shared (firmware + in-tree Sub-GHz FAP) live flag. Default is OFF. */
typedef struct {
    bool tx_unlock;
} DroplulRadio;
