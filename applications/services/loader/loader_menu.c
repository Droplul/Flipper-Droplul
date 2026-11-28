#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/menu.h>
#include <gui/modules/submenu.h>
#include <assets_icons.h>
#include <applications.h>
#include <archive/helpers/archive_favorites.h>
#include <theme/theme.h>

#include "loader.h"
#include "loader_menu.h"
#include "loader_menu_apps.h"
#include "loader_favorites.h"

#define TAG "LoaderMenu"

struct LoaderMenu {
    FuriThread* thread;
    void (*closed_cb)(void*);
    void* context;
    bool open_favorites;
};

static int32_t loader_menu_thread(void* p);

LoaderMenu* loader_menu_alloc_ex(void (*closed_cb)(void*), void* context, bool open_favorites) {
    LoaderMenu* loader_menu = malloc(sizeof(LoaderMenu));
    loader_menu->closed_cb = closed_cb;
    loader_menu->context = context;
    loader_menu->open_favorites = open_favorites;
    loader_menu->thread = furi_thread_alloc_ex(TAG, 1536, loader_menu_thread, loader_menu);
    furi_thread_start(loader_menu->thread);
    return loader_menu;
}

LoaderMenu* loader_menu_alloc(void (*closed_cb)(void*), void* context) {
    return loader_menu_alloc_ex(closed_cb, context, false);
}

void loader_menu_free(LoaderMenu* loader_menu) {
    furi_assert(loader_menu);
    furi_thread_join(loader_menu->thread);
    furi_thread_free(loader_menu->thread);
    free(loader_menu);
}

typedef enum {
    LoaderMenuViewPrimary,
    LoaderMenuViewSettings,
    LoaderMenuViewFavorites,
} LoaderMenuView;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    Menu* primary_menu;
    Submenu* settings_menu;
    Submenu* favorites_menu;
    /* Sized to what is listed (a few hundred bytes), not to the worst case (1.9 KB). */
    char (*app_names)[MAINMENU_APP_NAME_MAX];
    size_t app_count;
    char (*favorite_names)[MAINMENU_APP_NAME_MAX];
    size_t favorite_count;
    bool favorites_is_root;
    ThemeMenuIcons* theme_icons;
} LoaderMenuApp;

static void loader_menu_start(const char* name) {
    Loader* loader = furi_record_open(RECORD_LOADER);
    loader_start_with_gui_error(loader, name, NULL);
    furi_record_close(RECORD_LOADER);
}

static void loader_menu_applications_callback(void* context, uint32_t index);
static void loader_menu_switch_to_settings(void* context, uint32_t index);
static void loader_menu_apps_callback(void* context, uint32_t index);

/* This menu stays alive underneath the app it starts, so its themed icons (heap, loaded from the
 * theme pack) would occupy RAM for as long as that app runs. Swap them for the built-in flash
 * icons first and give the heap back; the next menu open loads the themed ones again. */
#define LOADER_MENU_KEEP_SELECTION UINT32_MAX /* opened as favorites: primary menu not shown */
static void loader_menu_drop_theme_icons(LoaderMenuApp* app, uint32_t selected) {
    if(!app->theme_icons) return;
    menu_reset(app->primary_menu);
    for(size_t i = 0; i < app->app_count; i++) {
        const Icon* icon = NULL;
        const char* start_name = NULL;
        if(!mainmenu_apps_lookup(app->app_names[i], &icon, &start_name)) continue;
        menu_add_item(app->primary_menu, start_name, icon, i, loader_menu_apps_callback, app);
    }
    size_t tail = app->app_count;
    menu_add_item(
        app->primary_menu, "Settings", &A_Settings_14, tail++, loader_menu_switch_to_settings, app);
    menu_add_item(
        app->primary_menu,
        LOADER_APPLICATIONS_NAME,
        &A_Plugins_14,
        tail++,
        loader_menu_applications_callback,
        app);
    if(selected != LOADER_MENU_KEEP_SELECTION) {
        menu_set_selected_item(app->primary_menu, selected);
        /* restarts the selected item's icon animation, like a fresh enter */
        view_dispatcher_switch_to_view(app->view_dispatcher, LoaderMenuViewPrimary);
    }
    theme_menu_icons_free(app->theme_icons);
    app->theme_icons = NULL;
    theme_menu_icons_release_idle();
}

static void loader_menu_apps_callback(void* context, uint32_t index) {
    LoaderMenuApp* app = context;
    if(index < app->app_count) {
        loader_menu_drop_theme_icons(app, index);
        loader_menu_start(app->app_names[index]);
    }
}

static void loader_menu_applications_callback(void* context, uint32_t index) {
    UNUSED(index);
    LoaderMenuApp* app = context;
    loader_menu_drop_theme_icons(app, app->app_count + 1);
    const char* name = LOADER_APPLICATIONS_NAME;
    loader_menu_start(name);
}

static void
    loader_menu_settings_menu_callback(void* context, InputType input_type, uint32_t index) {
    LoaderMenuApp* app = context;
    if(input_type == InputTypeShort) {
        const char* name = FLIPPER_SETTINGS_APPS[index].name;
        loader_menu_drop_theme_icons(app, LOADER_MENU_KEEP_SELECTION);
        loader_menu_start(name);
    } else if(input_type == InputTypeLong) {
        const char* name = FLIPPER_SETTINGS_APPS[index].name;
        archive_favorites_handle_setting_pin_unpin(name, NULL);
    }
}

static void loader_menu_favorites_callback(void* context, uint32_t index) {
    LoaderMenuApp* app = context;
    if(index < app->favorite_count) {
        loader_menu_drop_theme_icons(app, LOADER_MENU_KEEP_SELECTION);
        loader_menu_start(app->favorite_names[index]);
    }
}

static void loader_menu_switch_to_settings(void* context, uint32_t index) {
    UNUSED(index);
    LoaderMenuApp* app = context;
    view_dispatcher_switch_to_view(app->view_dispatcher, LoaderMenuViewSettings);
}

static uint32_t loader_menu_switch_to_primary(void* context) {
    UNUSED(context);
    return LoaderMenuViewPrimary;
}

static uint32_t loader_menu_favorites_previous(void* context) {
    LoaderMenuApp* app = context;
    return app->favorites_is_root ? VIEW_NONE : LoaderMenuViewPrimary;
}

static uint32_t loader_menu_exit(void* context) {
    UNUSED(context);
    return VIEW_NONE;
}

static bool
    loader_menu_name_listed(char names[][MAINMENU_APP_NAME_MAX], size_t count, const char* name) {
    for(size_t i = 0; i < count; i++) {
        if(strcmp(names[i], name) == 0) return true;
    }
    return false;
}

static void loader_menu_build_menu(LoaderMenuApp* app, LoaderMenu* menu) {
    UNUSED(menu);
    char(*menu_names)[MAINMENU_APP_NAME_MAX] =
        malloc(sizeof(char) * MAINMENU_APPS_MAX * MAINMENU_APP_NAME_MAX);
    furi_check(menu_names);
    size_t menu_count = mainmenu_apps_load(menu_names, MAINMENU_APPS_MAX);
    if(menu_count == 0) {
        mainmenu_apps_defaults(menu_names, &menu_count);
    }

    char(*favorites)[MAINMENU_APP_NAME_MAX] =
        malloc(sizeof(char) * FAVORITE_APPS_MAX * MAINMENU_APP_NAME_MAX);
    furi_check(favorites);
    app->favorite_count = favorite_apps_load(favorites, FAVORITE_APPS_MAX);
    /* keep only what was loaded */
    app->favorite_names = malloc(sizeof(char) * (app->favorite_count + 1) * MAINMENU_APP_NAME_MAX);
    furi_check(app->favorite_names);
    memcpy(
        app->favorite_names,
        favorites,
        sizeof(char) * app->favorite_count * MAINMENU_APP_NAME_MAX);
    free(favorites);
    app->app_names =
        malloc(sizeof(char) * (menu_count + app->favorite_count + 1) * MAINMENU_APP_NAME_MAX);
    furi_check(app->app_names);
    app->app_count = 0;

    /* Pinned favorites first, then the rest of the main menu (no duplicates). */
    for(size_t i = 0; i < app->favorite_count; i++) {
        const Icon* icon = NULL;
        const char* start_name = NULL;
        if(!mainmenu_apps_lookup(app->favorite_names[i], &icon, &start_name)) {
            continue;
        }
        strlcpy(app->app_names[app->app_count], app->favorite_names[i], MAINMENU_APP_NAME_MAX);
        icon = theme_menu_icons_get(app->theme_icons, app->app_names[app->app_count], icon);
        menu_add_item(
            app->primary_menu, start_name, icon, app->app_count, loader_menu_apps_callback, app);
        app->app_count++;
    }

    for(size_t i = 0; i < menu_count; i++) {
        if(loader_menu_name_listed(app->app_names, app->app_count, menu_names[i])) {
            continue;
        }
        const Icon* icon = NULL;
        const char* start_name = NULL;
        if(!mainmenu_apps_lookup(menu_names[i], &icon, &start_name)) {
            continue;
        }
        strlcpy(app->app_names[app->app_count], menu_names[i], MAINMENU_APP_NAME_MAX);
        icon = theme_menu_icons_get(app->theme_icons, app->app_names[app->app_count], icon);
        menu_add_item(
            app->primary_menu, start_name, icon, app->app_count, loader_menu_apps_callback, app);
        app->app_count++;
    }
    free(menu_names);

    size_t tail = app->app_count;
    menu_add_item(
        app->primary_menu,
        "Settings",
        theme_menu_icons_get(app->theme_icons, "Settings", &A_Settings_14),
        tail++,
        loader_menu_switch_to_settings,
        app);
    menu_add_item(
        app->primary_menu,
        LOADER_APPLICATIONS_NAME,
        theme_menu_icons_get(app->theme_icons, LOADER_APPLICATIONS_NAME, &A_Plugins_14),
        tail++,
        loader_menu_applications_callback,
        app);
}

static void loader_menu_build_submenu(LoaderMenuApp* app, LoaderMenu* loader_menu) {
    UNUSED(loader_menu);
    for(size_t i = 0; i < FLIPPER_SETTINGS_APPS_COUNT; i++) {
        submenu_add_item_ex(
            app->settings_menu,
            FLIPPER_SETTINGS_APPS[i].name,
            i,
            loader_menu_settings_menu_callback,
            app);
    }
}

static void loader_menu_build_favorites(LoaderMenuApp* app) {
    submenu_set_header(app->favorites_menu, "Favorites");
    if(app->favorite_count == 0) {
        submenu_add_item(app->favorites_menu, "No favorites yet", 0, NULL, app);
        submenu_add_item(app->favorites_menu, "Add in Desktop → Favorites", 1, NULL, app);
    } else {
        for(size_t i = 0; i < app->favorite_count; i++) {
            const char* start_name = app->favorite_names[i];
            mainmenu_apps_lookup(app->favorite_names[i], NULL, &start_name);
            submenu_add_item(
                app->favorites_menu, start_name, i, loader_menu_favorites_callback, app);
        }
    }
}

static LoaderMenuApp* loader_menu_app_alloc(LoaderMenu* loader_menu) {
    LoaderMenuApp* app = malloc(sizeof(LoaderMenuApp));
    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    app->primary_menu = menu_alloc();
    app->settings_menu = submenu_alloc();
    app->favorites_menu = submenu_alloc();
    app->theme_icons = theme_menu_icons_alloc();
    app->favorites_is_root = loader_menu->open_favorites;

    loader_menu_build_menu(app, loader_menu);
    loader_menu_build_submenu(app, loader_menu);
    loader_menu_build_favorites(app);

    View* primary_view = menu_get_view(app->primary_menu);
    view_set_context(primary_view, app->primary_menu);
    view_set_previous_callback(primary_view, loader_menu_exit);
    view_dispatcher_add_view(app->view_dispatcher, LoaderMenuViewPrimary, primary_view);

    View* settings_view = submenu_get_view(app->settings_menu);
    view_set_context(settings_view, app->settings_menu);
    view_set_previous_callback(settings_view, loader_menu_switch_to_primary);
    view_dispatcher_add_view(app->view_dispatcher, LoaderMenuViewSettings, settings_view);

    View* favorites_view = submenu_get_view(app->favorites_menu);
    view_set_context(favorites_view, app);
    view_set_previous_callback(favorites_view, loader_menu_favorites_previous);
    view_dispatcher_add_view(app->view_dispatcher, LoaderMenuViewFavorites, favorites_view);

    view_dispatcher_switch_to_view(
        app->view_dispatcher,
        loader_menu->open_favorites ? LoaderMenuViewFavorites : LoaderMenuViewPrimary);

    return app;
}

static void loader_menu_app_free(LoaderMenuApp* app) {
    view_dispatcher_remove_view(app->view_dispatcher, LoaderMenuViewPrimary);
    view_dispatcher_remove_view(app->view_dispatcher, LoaderMenuViewSettings);
    view_dispatcher_remove_view(app->view_dispatcher, LoaderMenuViewFavorites);
    view_dispatcher_free(app->view_dispatcher);

    menu_free(app->primary_menu);
    submenu_free(app->settings_menu);
    submenu_free(app->favorites_menu);
    theme_menu_icons_free(app->theme_icons);
    furi_record_close(RECORD_GUI);
    free(app->app_names);
    free(app->favorite_names);
    free(app);
}

static int32_t loader_menu_thread(void* p) {
    LoaderMenu* loader_menu = p;
    furi_assert(loader_menu);

    LoaderMenuApp* app = loader_menu_app_alloc(loader_menu);

    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_run(app->view_dispatcher);

    if(loader_menu->closed_cb) {
        loader_menu->closed_cb(loader_menu->context);
    }

    loader_menu_app_free(app);

    return 0;
}
