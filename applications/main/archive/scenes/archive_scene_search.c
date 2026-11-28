#include "../archive_i.h"
#include "../helpers/archive_files.h"
#include "../helpers/archive_browser.h"
#include "../helpers/archive_search_logic.h"
#include "archive/views/archive_browser_view.h"
#include <toolbox/dir_walk.h>
#include <toolbox/path.h>

#define SCENE_SEARCH_CUSTOM_EVENT (0UL)

void archive_scene_search_text_input_callback(void* context) {
    ArchiveApp* archive = (ArchiveApp*)context;
    view_dispatcher_send_custom_event(archive->view_dispatcher, SCENE_SEARCH_CUSTOM_EVENT);
}

void archive_scene_search_on_enter(void* context) {
    ArchiveApp* archive = context;

    TextInput* text_input = archive->text_input;
    archive->text_store[0] = '\0';
    text_input_set_header_text(text_input, "Search for files:");
    text_input_set_minimum_length(text_input, 1);
    text_input_set_result_callback(
        text_input,
        archive_scene_search_text_input_callback,
        context,
        archive->text_store,
        MAX_NAME_LEN,
        false);

    view_dispatcher_switch_to_view(archive->view_dispatcher, ArchiveViewTextInput);
}

typedef struct {
    ArchiveApp* archive;
    Storage* storage;
    FuriString* path;
    FuriString* name;
    uint32_t count;
    const char* limit_notice;
} ArchiveSearchState;

static bool archive_search_running(ArchiveSearchState* st) {
    return scene_manager_get_scene_state(st->archive->scene_manager, ArchiveAppSceneSearch);
}

/* Adds one hit if the name matches. Returns false when the search has to stop (limit reached). */
static bool
    archive_search_check_entry(ArchiveSearchState* st, const char* path, const FileInfo* info) {
    path_extract_basename(path, st->name);
    if(strcasestr(furi_string_get_cstr(st->name), st->archive->text_store) == NULL) return true;

    ArchiveSearchVerdict verdict = archive_search_logic_verdict(st->count, memmgr_get_free_heap());
    if(verdict == ArchiveSearchVerdictTooMany) {
        st->limit_notice = "/app:search/Too many hits, refine";
        return false;
    } else if(verdict == ArchiveSearchVerdictLowMemory) {
        st->limit_notice = "/app:search/Low memory, refine";
        return false;
    }
    archive_add_file_item(st->archive->browser, file_info_is_dir(info), path);
    archive_set_item_count(st->archive->browser, ++st->count);
    return true;
}

/* Recursive walk below `root`. Returns false when the search has to stop. */
static bool archive_search_walk(ArchiveSearchState* st, const char* root) {
    bool keep_going = true;
    DirWalk* dir_walk = dir_walk_alloc(st->storage);
    dir_walk_set_recursive(dir_walk, true);
    FileInfo fileinfo;

    if(dir_walk_open(dir_walk, root)) {
        while(archive_search_running(st)) {
            DirWalkResult result = dir_walk_read(dir_walk, st->path, &fileinfo);
            if(result == DirWalkError || result == DirWalkLast) break;
            const char* path = furi_string_get_cstr(st->path);
            if(archive_search_logic_is_excluded(path)) continue;
            if(!archive_search_check_entry(st, path, &fileinfo)) {
                keep_going = false;
                break;
            }
        }
    }
    dir_walk_free(dir_walk);
    return keep_going;
}

/* The excluded folders (/ext/dolphin, /ext/dolphin_themes: thousands of animation frames) sit
 * directly below /ext. A walk from /ext would still descend into them and only drop the hits, so
 * /ext is listed one level at a time and the excluded folders are never opened. */
static void archive_search_walk_ext(ArchiveSearchState* st) {
    File* dir = storage_file_alloc(st->storage);
    char* entry_name = malloc(MAX_NAME_LEN);
    FileInfo info;
    FuriString* sub = furi_string_alloc();

    if(storage_dir_open(dir, STORAGE_EXT_PATH_PREFIX)) {
        while(archive_search_running(st) &&
              storage_dir_read(dir, &info, entry_name, MAX_NAME_LEN)) {
            furi_string_printf(sub, STORAGE_EXT_PATH_PREFIX "/%s", entry_name);
            const char* path = furi_string_get_cstr(sub);
            if(archive_search_logic_is_excluded(path)) continue;
            if(!archive_search_check_entry(st, path, &info)) break;
            if(file_info_is_dir(&info) && !archive_search_walk(st, path)) break;
        }
    }
    storage_dir_close(dir);
    storage_file_free(dir);
    free(entry_name);
    furi_string_free(sub);
}

static int32_t archive_scene_search_dirwalk(void* context) {
    ArchiveApp* archive = context;
    ArchiveSearchState st = {
        .archive = archive,
        .storage = furi_record_open(RECORD_STORAGE),
        .path = furi_string_alloc(),
        .name = furi_string_alloc(),
        .count = 0,
        .limit_notice = NULL,
    };

    const char* root = furi_string_get_cstr(archive->browser->path);
    if(root[0] == '\0' || strncmp(root, "/app:", 5) == 0) {
        root = STORAGE_EXT_PATH_PREFIX;
    }

    if(strcmp(root, STORAGE_EXT_PATH_PREFIX) == 0) {
        archive_search_walk_ext(&st);
    } else {
        archive_search_walk(&st, root);
    }

    if(archive_search_running(&st)) {
        /* one message: the limit notice, else "no results" */
        if(st.limit_notice) {
            archive_add_app_item(archive->browser, st.limit_notice);
            archive_set_item_count(archive->browser, st.count + 1);
        } else if(st.count == 0) {
            archive_add_app_item(archive->browser, "/app:search/No results found");
            archive_set_item_count(archive->browser, 1);
        }
    }

    scene_manager_set_scene_state(archive->scene_manager, ArchiveAppSceneSearch, false);

    furi_string_free(st.name);
    furi_string_free(st.path);
    furi_record_close(RECORD_STORAGE);
    return 0;
}

bool archive_scene_search_on_event(void* context, SceneManagerEvent event) {
    ArchiveApp* archive = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SCENE_SEARCH_CUSTOM_EVENT) {
            if(archive->search_thread) {
                scene_manager_set_scene_state(
                    archive->scene_manager, ArchiveAppSceneSearch, false);
                furi_thread_join(archive->search_thread);
                furi_thread_free(archive->search_thread);
                archive->search_thread = NULL;
            }

            archive_file_array_rm_all(archive->browser);
            archive->browser->search_active = true;
            scene_manager_set_scene_state(archive->scene_manager, ArchiveAppSceneSearch, true);
            archive->search_thread =
                furi_thread_alloc_ex("ArchiveSearch", 2048, archive_scene_search_dirwalk, archive);
            furi_thread_start(archive->search_thread);

            scene_manager_previous_scene(archive->scene_manager);
            consumed = true;
        }
    }
    return consumed;
}

void archive_scene_search_on_exit(void* context) {
    ArchiveApp* archive = context;
    text_input_reset(archive->text_input);
}
