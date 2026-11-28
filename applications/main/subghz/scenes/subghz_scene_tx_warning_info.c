#include "../subghz_i.h"

void subghz_scene_tx_warning_info_on_enter(void* context) {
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
        "can desync real receivers.\n"
        "\n"
        "Enable only in Radio Settings.");

    view_dispatcher_switch_to_view(subghz->view_dispatcher, SubGhzViewIdWidget);
}

bool subghz_scene_tx_warning_info_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void subghz_scene_tx_warning_info_on_exit(void* context) {
    SubGhz* subghz = context;
    widget_reset(subghz->widget);
}
