#include "subghz_last_settings.h"

#include <furi.h>
#include <storage/storage.h>
#include <flipper_format/flipper_format.h>

#define TAG "SubGhzLastSettings"

#define SUBGHZ_LAST_SETTING_FILE_TYPE    "Flipper SubGhz Last Setting File"
#define SUBGHZ_LAST_SETTING_FILE_VERSION 2
#define SUBGHZ_LAST_SETTINGS_PATH        EXT_PATH("subghz/assets/last_subghz.settings")

SubGhzLastSettings* subghz_last_settings_alloc(void) {
    SubGhzLastSettings* instance = malloc(sizeof(SubGhzLastSettings));
    instance->frequency = SUBGHZ_LAST_SETTING_DEFAULT_FREQUENCY;
    instance->preset_index = SUBGHZ_LAST_SETTING_DEFAULT_PRESET;
    instance->warning_ack = false;
    instance->tx_unlock = false;
    instance->tx_unlock = false;
    return instance;
}

void subghz_last_settings_free(SubGhzLastSettings* instance) {
    furi_assert(instance);
    free(instance);
}

void subghz_last_settings_load(SubGhzLastSettings* instance) {
    furi_assert(instance);
    instance->frequency = SUBGHZ_LAST_SETTING_DEFAULT_FREQUENCY;
    instance->preset_index = SUBGHZ_LAST_SETTING_DEFAULT_PRESET;
    instance->warning_ack = false;
    instance->tx_unlock = false;

    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* file = flipper_format_file_alloc(storage);
    FuriString* temp_str = furi_string_alloc();
    uint32_t version = 0;

    if(storage_sd_status(storage) == FSE_OK &&
       flipper_format_file_open_existing(file, SUBGHZ_LAST_SETTINGS_PATH)) {
        do {
            if(!flipper_format_read_header(file, temp_str, &version)) break;
            if(strcmp(furi_string_get_cstr(temp_str), SUBGHZ_LAST_SETTING_FILE_TYPE) != 0) break;
            flipper_format_read_uint32(file, "Frequency", &instance->frequency, 1);
            flipper_format_rewind(file);
            flipper_format_read_header(file, temp_str, &version);
            flipper_format_read_uint32(file, "Preset", &instance->preset_index, 1);
            flipper_format_rewind(file);
            flipper_format_read_header(file, temp_str, &version);
            flipper_format_read_bool(file, "WarningAck", &instance->warning_ack, 1);
            flipper_format_rewind(file);
            flipper_format_read_header(file, temp_str, &version);
            flipper_format_read_bool(file, "TxUnlock", &instance->tx_unlock, 1);
        } while(false);
    }


    furi_string_free(temp_str);
    flipper_format_free(file);
    furi_record_close(RECORD_STORAGE);
}

bool subghz_last_settings_save(SubGhzLastSettings* instance) {
    furi_assert(instance);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* file = flipper_format_file_alloc(storage);
    bool ok = false;

    do {
        if(!storage_simply_mkdir(storage, EXT_PATH("subghz"))) break;
        if(!storage_simply_mkdir(storage, EXT_PATH("subghz/assets"))) break;
        if(!flipper_format_file_open_always(file, SUBGHZ_LAST_SETTINGS_PATH)) break;
        if(!flipper_format_write_header_cstr(
               file, SUBGHZ_LAST_SETTING_FILE_TYPE, SUBGHZ_LAST_SETTING_FILE_VERSION))
            break;
        if(!flipper_format_write_uint32(file, "Frequency", &instance->frequency, 1)) break;
        if(!flipper_format_write_uint32(file, "Preset", &instance->preset_index, 1)) break;
        if(!flipper_format_write_bool(file, "WarningAck", &instance->warning_ack, 1)) break;
        if(!flipper_format_write_bool(file, "TxUnlock", &instance->tx_unlock, 1)) break;
        ok = true;
    } while(false);

    flipper_format_free(file);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

