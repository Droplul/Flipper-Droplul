#include "loader_menu_apps.h"

#include <furi.h>

#include <applications.h>
#include <toolbox/stream/file_stream.h>
#include <toolbox/stream/stream.h>

static void mainmenu_apps_copy_name(char* dst, const char* src) {
    strlcpy(dst, src, MAINMENU_APP_NAME_MAX);
}

void mainmenu_apps_defaults(char names[][MAINMENU_APP_NAME_MAX], size_t* count) {
    size_t n = 0;
    for(size_t i = 0; i < FLIPPER_EXTERNAL_APPS_COUNT && n < MAINMENU_APPS_MAX; i++) {
        mainmenu_apps_copy_name(names[n++], FLIPPER_EXTERNAL_APPS[i].name);
    }
    for(size_t i = 0; i < FLIPPER_APPS_COUNT && n < MAINMENU_APPS_MAX; i++) {
        mainmenu_apps_copy_name(names[n++], FLIPPER_APPS[i].name);
    }
    *count = n;
}

bool mainmenu_apps_lookup(const char* name, const Icon** icon, const char** start_name) {
    if(!name || name[0] == '\0') {
        return false;
    }
    for(size_t i = 0; i < FLIPPER_APPS_COUNT; i++) {
        if(strcmp(name, FLIPPER_APPS[i].name) == 0) {
            if(icon) *icon = FLIPPER_APPS[i].icon;
            if(start_name) *start_name = FLIPPER_APPS[i].name;
            return true;
        }
    }
    for(size_t i = 0; i < FLIPPER_EXTERNAL_APPS_COUNT; i++) {
        if(strcmp(name, FLIPPER_EXTERNAL_APPS[i].name) == 0) {
            if(icon) *icon = FLIPPER_EXTERNAL_APPS[i].icon;
            if(start_name) *start_name = FLIPPER_EXTERNAL_APPS[i].name;
            return true;
        }
    }
    return false;
}

size_t mainmenu_apps_load(char names[][MAINMENU_APP_NAME_MAX], size_t max) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    Stream* stream = file_stream_alloc(storage);
    FuriString* line = furi_string_alloc();
    size_t count = 0;
    uint32_t version = 0;

    do {
        if(!file_stream_open(stream, MAINMENU_APPS_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) break;
        if(!stream_read_line(stream, line)) break;
        if(sscanf(furi_string_get_cstr(line), "MenuAppList Version %lu", &version) != 1) break;
        if(version > MAINMENU_APPS_VERSION) break;

        while(count < max && stream_read_line(stream, line)) {
            furi_string_trim(line);
            if(furi_string_empty(line)) continue;
            const char* raw = furi_string_get_cstr(line);
            if(!mainmenu_apps_lookup(raw, NULL, NULL)) continue;
            mainmenu_apps_copy_name(names[count++], raw);
        }
    } while(false);

    furi_string_free(line);
    stream_free(stream);
    furi_record_close(RECORD_STORAGE);
    return count;
}

bool mainmenu_apps_save(char names[][MAINMENU_APP_NAME_MAX], size_t count) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    Stream* stream = file_stream_alloc(storage);
    bool ok = false;

    do {
        if(!file_stream_open(stream, MAINMENU_APPS_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) break;
        if(!stream_write_format(stream, "MenuAppList Version %u\n", MAINMENU_APPS_VERSION)) break;
        ok = true;
        for(size_t i = 0; i < count; i++) {
            if(names[i][0] == '\0') continue;
            if(!stream_write_format(stream, "%s\n", names[i])) {
                ok = false;
                break;
            }
        }
    } while(false);

    stream_free(stream);
    furi_record_close(RECORD_STORAGE);
    return ok;
}

size_t mainmenu_apps_hidden(
    const char visible[][MAINMENU_APP_NAME_MAX],
    size_t visible_count,
    char hidden[][MAINMENU_APP_NAME_MAX],
    size_t max) {
    char(*all)[MAINMENU_APP_NAME_MAX] =
        malloc(sizeof(char) * MAINMENU_APPS_MAX * MAINMENU_APP_NAME_MAX);
    furi_check(all);
    size_t all_count = 0;
    mainmenu_apps_defaults(all, &all_count);

    size_t n = 0;
    for(size_t i = 0; i < all_count && n < max; i++) {
        bool shown = false;
        for(size_t j = 0; j < visible_count; j++) {
            if(strcmp(all[i], visible[j]) == 0) {
                shown = true;
                break;
            }
        }
        if(!shown) {
            mainmenu_apps_copy_name(hidden[n++], all[i]);
        }
    }
    free(all);
    return n;
}
