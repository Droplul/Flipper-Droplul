#include <furi.h>
#include <gui/gui.h>
#include <gui/modules/widget.h>
#include <gui/view_dispatcher.h>

static bool droplul_pack_back_callback(void* context) {
    ViewDispatcher* view_dispatcher = context;
    view_dispatcher_stop(view_dispatcher);
    return true;
}

int32_t droplul_pack_app(void* p) {
    UNUSED(p);

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewDispatcher* view_dispatcher = view_dispatcher_alloc();
    Widget* widget = widget_alloc();

    widget_add_text_scroll_element(
        widget,
        0,
        0,
        128,
        64,
        "Bundled app pack\n"
        "\n"
        "Official catalog FAPs\n"
        "for API 88.2 are in\n"
        "Apps, grouped by\n"
        "category.\n"
        "\n"
        "Not included:\n"
        "- Sub-GHz jamming\n"
        "- BLE spam\n"
        "- MAC/serial spoof\n"
        "\n"
        "Install extras later\n"
        "via Flipper Lab if\n"
        "you want more apps.\n"
        "\n"
        "Press BACK to exit.");

    view_dispatcher_set_event_callback_context(view_dispatcher, view_dispatcher);
    view_dispatcher_set_navigation_event_callback(view_dispatcher, droplul_pack_back_callback);
    view_dispatcher_attach_to_gui(view_dispatcher, gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_add_view(view_dispatcher, 0, widget_get_view(widget));
    view_dispatcher_switch_to_view(view_dispatcher, 0);
    view_dispatcher_run(view_dispatcher);

    view_dispatcher_remove_view(view_dispatcher, 0);
    widget_free(widget);
    view_dispatcher_free(view_dispatcher);
    furi_record_close(RECORD_GUI);
    return 0;
}
