#include "droplul_radio.h"

#include <storage/storage.h>

#define TAG "DroplulRadio"

/* The live flag lives in furi_hal_region.c (always linked into firmware). */
extern DroplulRadio droplul_radio_state;

void droplul_radio_on_system_start(void) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, DROPLUL_RADIO_UNLOCK_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        uint8_t value = 0;
        if(storage_file_read(file, &value, 1) == 1) {
            droplul_radio_state.tx_unlock = value != 0;
        }
        storage_file_close(file);
    }
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);

    furi_record_create(RECORD_DROPLUL_RADIO, &droplul_radio_state);
    FURI_LOG_I(TAG, "TX unlock %s", droplul_radio_state.tx_unlock ? "ON" : "OFF");
}
