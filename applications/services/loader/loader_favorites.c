#include "loader_favorites.h"

#include <furi.h>
#include <toolbox/stream/file_stream.h>
#include <toolbox/stream/stream.h>

static void favorite_apps_copy_name(char* dst, const char* src) {
    strlcpy(dst, src, MAINMENU_APP_NAME_MAX);
}

size_t favorite_apps_load(char names[][MAINMENU_APP_NAME_MAX], size_t max) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    Stream* stream = file_stream_alloc(storage);
    FuriString* line = furi_string_alloc();
    size_t count = 0;
    uint32_t version = 0;

    do {
        if(!file_stream_open(stream, FAVORITE_APPS_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) break;
        if(!stream_read_line(stream, line)) break;
        if(sscanf(furi_string_get_cstr(line), "FavoriteAppList Version %lu", &version) != 1) break;
        if(version > FAVORITE_APPS_VERSION) break;

        while(count < max && stream_read_line(stream, line)) {
            furi_string_trim(line);
            if(furi_string_empty(line)) continue;
            const char* raw = furi_string_get_cstr(line);
            if(!mainmenu_apps_lookup(raw, NULL, NULL)) continue;
            if(favorite_apps_contains(names, count, raw)) continue;
            favorite_apps_copy_name(names[count++], raw);
        }
    } while(false);

    furi_string_free(line);
    stream_free(stream);
    furi_record_close(RECORD_STORAGE);
    return count;
}

bool favorite_apps_save(char names[][MAINMENU_APP_NAME_MAX], size_t count) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    Stream* stream = file_stream_alloc(storage);
    bool ok = false;

    do {
        if(!file_stream_open(stream, FAVORITE_APPS_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) break;
        if(!stream_write_format(stream, "FavoriteAppList Version %u\n", FAVORITE_APPS_VERSION))
            break;
        ok = true;
        for(size_t i = 0; i < count; i++) {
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

bool favorite_apps_contains(
    const char names[][MAINMENU_APP_NAME_MAX],
    size_t count,
    const char* name) {
    if(!name) return false;
    for(size_t i = 0; i < count; i++) {
        if(strcmp(names[i], name) == 0) return true;
    }
    return false;
}

bool favorite_apps_add(char names[][MAINMENU_APP_NAME_MAX], size_t* count, const char* name) {
    furi_assert(count);
    if(!name || !mainmenu_apps_lookup(name, NULL, NULL)) return false;
    if(*count >= FAVORITE_APPS_MAX) return false;
    if(favorite_apps_contains(names, *count, name)) return false;
    favorite_apps_copy_name(names[*count], name);
    *count += 1;
    return true;
}

void favorite_apps_remove(char names[][MAINMENU_APP_NAME_MAX], size_t* count, size_t index) {
    furi_assert(count);
    if(index >= *count) return;
    if((index + 1) < *count) {
        memmove(
            names[index],
            names[index + 1],
            (*count - index - 1) * MAINMENU_APP_NAME_MAX);
    }
    *count -= 1;
    memset(names[*count], 0, MAINMENU_APP_NAME_MAX);
}
