#include "../subghz_i.h" // IWYU pragma: keep
#include <droplul_radio/droplul_radio.h>
#include <storage/storage.h>
#include <lib/toolbox/value_index.h>
#include <applications/drivers/subghz/cc1101_ext/cc1101_ext_interconnect.h>
#include <lib/subghz/devices/cc1101_int/cc1101_int_interconnect.h>

enum SubGhzRadioSettingIndex {
    SubGhzRadioSettingIndexDevice,
    SubGhzRadioSettingIndexTxUnlock,
};

static const char* const tx_unlock_text[2] = {"OFF", "ON"};

#define RADIO_DEVICE_COUNT 2
const char* const radio_device_text[RADIO_DEVICE_COUNT] = {
    "Internal",
    "External",
};

const uint32_t radio_device_value[RADIO_DEVICE_COUNT] = {
    SubGhzRadioDeviceTypeInternal,
    SubGhzRadioDeviceTypeExternalCC1101,
};

const char* const radio_device_name[RADIO_DEVICE_COUNT] = {
    SUBGHZ_DEVICE_CC1101_INT_NAME,
    SUBGHZ_DEVICE_CC1101_EXT_NAME,
};

static uint8_t subghz_scene_radio_settings_next_index_connect_ext_device(
    SubGhz* subghz,
    uint8_t current_index) {
    uint8_t index = 0;
    for(index = current_index; index < RADIO_DEVICE_COUNT; index++) {
        if(subghz_txrx_radio_device_is_external_connected(subghz->txrx, radio_device_name[index])) {
            break;
        }
    }
    if(index == RADIO_DEVICE_COUNT) index = 0;
    return index;
}

static void subghz_scene_radio_settings_set_device(VariableItem* item) {
    SubGhz* subghz = variable_item_get_context(item);
    uint8_t current_index = variable_item_get_current_value_index(item);
    uint8_t index =
        subghz_scene_radio_settings_next_index_connect_ext_device(subghz, current_index);
    variable_item_set_current_value_text(item, radio_device_text[index]);
    subghz_txrx_radio_device_set(subghz->txrx, radio_device_value[index]);
}

static void subghz_scene_radio_settings_apply_unlock(SubGhz* subghz, bool enabled) {
    if(subghz->last_settings) {
        subghz->last_settings->tx_unlock = enabled;
        subghz_last_settings_save(subghz->last_settings);
    }
    if(furi_record_exists(RECORD_DROPLUL_RADIO)) {
        DroplulRadio* radio = furi_record_open(RECORD_DROPLUL_RADIO);
        radio->tx_unlock = enabled;
        furi_record_close(RECORD_DROPLUL_RADIO);
    }
    /* Persist for the next boot (firmware startup reloads this file). */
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

static void subghz_scene_radio_settings_set_tx_unlock(VariableItem* item) {
    SubGhz* subghz = variable_item_get_context(item);
    uint8_t index = variable_item_get_current_value_index(item);
    if(index) {
        /* Turning on requires the warning acknowledgement. */
        variable_item_set_current_value_index(item, 0);
        variable_item_set_current_value_text(item, tx_unlock_text[0]);
        scene_manager_next_scene(subghz->scene_manager, SubGhzSceneTxWarning);
        return;
    }
    subghz_scene_radio_settings_apply_unlock(subghz, false);
    variable_item_set_current_value_text(item, tx_unlock_text[0]);
}

void subghz_scene_radio_settings_on_enter(void* context) {
    SubGhz* subghz = context;
    VariableItem* item;
    uint8_t value_index;

    uint8_t value_count_device = RADIO_DEVICE_COUNT;

    if(subghz_txrx_radio_device_get(subghz->txrx) == SubGhzRadioDeviceTypeInternal &&
       !subghz_scene_radio_settings_next_index_connect_ext_device(subghz, 1))
        value_count_device = 1;

    item = variable_item_list_add(
        subghz->variable_item_list,
        "Module",
        value_count_device,
        subghz_scene_radio_settings_set_device,
        subghz);
    value_index = value_index_uint32(
        subghz_txrx_radio_device_get(subghz->txrx), radio_device_value, value_count_device);
    variable_item_set_current_value_index(item, value_index);
    variable_item_set_current_value_text(item, radio_device_text[value_index]);

    uint8_t unlock = (subghz->last_settings && subghz->last_settings->tx_unlock) ? 1 : 0;
    item = variable_item_list_add(
        subghz->variable_item_list,
        "TX unlock",
        2,
        subghz_scene_radio_settings_set_tx_unlock,
        subghz);
    variable_item_set_current_value_index(item, unlock);
    variable_item_set_current_value_text(item, tx_unlock_text[unlock]);

    view_dispatcher_switch_to_view(subghz->view_dispatcher, SubGhzViewIdVariableItemList);
}

bool subghz_scene_radio_settings_on_event(void* context, SceneManagerEvent event) {
    SubGhz* subghz = context;
    bool consumed = false;
    UNUSED(subghz);
    UNUSED(event);

    return consumed;
}

void subghz_scene_radio_settings_on_exit(void* context) {
    SubGhz* subghz = context;
    variable_item_list_set_selected_item(subghz->variable_item_list, 0);
    variable_item_list_reset(subghz->variable_item_list);
}
