#pragma once

#include <furi.h>
#include <storage/storage.h>

#define RECORD_DROPLUL_RADIO      "droplul_radio"
#define DROPLUL_RADIO_UNLOCK_PATH INT_PATH(".droplul_tx_unlock")

/* Shared (firmware + in-tree Sub-GHz FAP) live flag. Default is OFF.
 * The /int/.droplul_tx_unlock file is the only persisted source. */
typedef struct {
    bool tx_unlock;
} DroplulRadio;

static inline bool droplul_radio_is_unlocked(void) {
    if(!furi_record_exists(RECORD_DROPLUL_RADIO)) {
        return false;
    }
    DroplulRadio* radio = furi_record_open(RECORD_DROPLUL_RADIO);
    bool unlock = radio->tx_unlock;
    furi_record_close(RECORD_DROPLUL_RADIO);
    return unlock;
}

/** Update the live flag and persist it to /int/.droplul_tx_unlock. */
static inline void droplul_radio_set_unlocked(bool enabled) {
    if(furi_record_exists(RECORD_DROPLUL_RADIO)) {
        DroplulRadio* radio = furi_record_open(RECORD_DROPLUL_RADIO);
        radio->tx_unlock = enabled;
        furi_record_close(RECORD_DROPLUL_RADIO);
    }
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, DROPLUL_RADIO_UNLOCK_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        uint8_t value = enabled ? 1 : 0;
        storage_file_write(file, &value, 1);
        storage_file_close(file);
    }
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}
