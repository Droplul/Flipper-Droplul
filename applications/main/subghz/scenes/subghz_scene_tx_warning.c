#include "../subghz_i.h"
#include <droplul_radio/droplul_radio.h>
#include <storage/storage.h>

static void subghz_scene_tx_warning_callback(GuiButtonType result, InputType type, void* context) {
    SubGhz* subghz = context;
    if((result == GuiButtonTypeCenter) && (type == InputTypeShort)) {
        view_dispatcher_send_custom_event(
            subghz->view_dispatcher, SubGhzCustomEventSceneTxWarningAck);
    }
}

void subghz_scene_tx_warning_on_enter(void* context) {
    SubGhz* subghz = context;

    widget_add_string_element(
        subghz->widget, 64, 0, AlignCenter, AlignTop, FontPrimary, "TX Unlock Warning");
    widget_add_string_multiline_element(
        subghz->widget,
        0,
        12,
        AlignLeft,
        AlignTop,
        FontSecondary,
        "Own risk: check local law.\n"
        "Extended bands can damage\n"
        "the CC1101. Rolling-code TX\n"
        "can desync real receivers.");
    widget_add_button_element(
        subghz->widget,
        GuiButtonTypeCenter,
        "I Understand",
        subghz_scene_tx_warning_callback,
        subghz);

    view_dispatcher_switch_to_view(subghz->view_dispatcher, SubGhzViewIdWidget);
}

bool subghz_scene_tx_warning_on_event(void* context, SceneManagerEvent event) {
    SubGhz* subghz = context;
    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SubGhzCustomEventSceneTxWarningAck) {
            if(subghz->last_settings) {
                subghz->last_settings->warning_ack = true;
                subghz->last_settings->tx_unlock = true;
                subghz_last_settings_save(subghz->last_settings);
            }
            if(furi_record_exists(RECORD_DROPLUL_RADIO)) {
                DroplulRadio* radio = furi_record_open(RECORD_DROPLUL_RADIO);
                radio->tx_unlock = true;
                furi_record_close(RECORD_DROPLUL_RADIO);
            }
            Storage* storage = furi_record_open(RECORD_STORAGE);
            File* file = storage_file_alloc(storage);
            if(storage_file_open(file, DROPLUL_RADIO_UNLOCK_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
                uint8_t value = 1;
                storage_file_write(file, &value, 1);
                storage_file_close(file);
            }
            storage_file_free(file);
            furi_record_close(RECORD_STORAGE);
            if(scene_manager_has_previous_scene(subghz->scene_manager, SubGhzSceneStart)) {
                scene_manager_search_and_switch_to_previous_scene(
                    subghz->scene_manager, SubGhzSceneStart);
            } else {
                scene_manager_next_scene(subghz->scene_manager, SubGhzSceneStart);
            }
            return true;
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        if(scene_manager_has_previous_scene(subghz->scene_manager, SubGhzSceneStart)) {
            return false;
        }
        scene_manager_stop(subghz->scene_manager);
        view_dispatcher_stop(subghz->view_dispatcher);
        return true;
    }
    return false;
}

void subghz_scene_tx_warning_on_exit(void* context) {
    SubGhz* subghz = context;
    widget_reset(subghz->widget);
}
