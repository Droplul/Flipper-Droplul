
#include <stdint.h>
#include <string.h>
#include <flipper_format/flipper_format.h>
#include <furi.h>
#include <core/dangerous_defines.h>
#include <storage/storage.h>
#include <gui/icon_i.h>

#include "animation_manager.h"
#include "animation_storage.h"
#include <assets_dolphin_internal.h>
#include <assets_dolphin_blocking.h>
#include <theme/theme.h>
#include <dolphin/dolphin.h>

#define TAG "AnimationStorage"

#define ANIMATION_META_FILE     "meta.txt"
#define ANIMATION_MANIFEST_FILE "manifest.txt"

/* Theme engine: animation folder follows Settings -> Theme (default /ext/dolphin) */
static FuriString* animation_storage_path(const char* relative) {
    FuriString* path = furi_string_alloc();
    theme_get_animation_dir(path);
    furi_string_cat_printf(path, "/%s", relative);
    return path;
}

/* Manifest cache: a 400-entry /ext/dolphin manifest is ~34 KB. Re-parsing it
 * with FlipperFormat on every idle selection can take 1-3 s on SD. Read once,
 * keep compact metadata in RAM, rebuild only when the theme animation
 * directory changes. fill_animation_list then keeps only entries that match
 * the current dolphin level/butthurt (cap ~150) so the list heap stays small.
 */
#define ANIM_MANIFEST_NAME_MAX   32
#define ANIM_MANIFEST_DIR_MAX    128
#define ANIM_MANIFEST_FILE_MAX   (48 * 1024)
#define ANIM_MANIFEST_CHUNK      256
#define ANIM_MANIFEST_LINE_MAX   128
#define ANIM_MANIFEST_ACTIVE_MAX 150

typedef struct {
    char name[ANIM_MANIFEST_NAME_MAX];
    uint8_t min_butthurt;
    uint8_t max_butthurt;
    uint8_t min_level;
    uint8_t max_level;
    uint8_t weight;
} AnimationManifestEntry;

static AnimationManifestEntry* anim_manifest_cache = NULL;
static size_t anim_manifest_cache_count = 0;
static char anim_manifest_cache_dir[ANIM_MANIFEST_DIR_MAX];

static void animation_storage_cache_reset(void) {
    free(anim_manifest_cache);
    anim_manifest_cache = NULL;
    anim_manifest_cache_count = 0;
    anim_manifest_cache_dir[0] = '\0';
}

static bool
    animation_storage_manifest_key(const char* line, size_t len, const char* key, uint32_t* out) {
    size_t klen = strlen(key);
    if(len <= klen + 2) return false;
    if(memcmp(line, key, klen) != 0) return false;
    if(line[klen] != ':') return false;
    const char* p = line + klen + 1;
    const char* end = line + len;
    while(p < end && (*p == ' ' || *p == '\t'))
        p++;
    uint32_t v = 0;
    bool any = false;
    while(p < end && *p >= '0' && *p <= '9') {
        v = v * 10 + (uint32_t)(*p - '0');
        p++;
        any = true;
    }
    if(!any) return false;
    *out = v;
    return true;
}

static bool animation_storage_commit_entry(
    AnimationManifestEntry** entries,
    size_t* cap,
    size_t* count,
    const AnimationManifestEntry* cur) {
    if(cur->name[0] == '\0') return true;
    if(*count == *cap) {
        size_t ncap = *cap ? *cap * 2 : 64;
        AnimationManifestEntry* n = realloc(*entries, ncap * sizeof(*n));
        if(!n) return false;
        *entries = n;
        *cap = ncap;
    }
    (*entries)[(*count)++] = *cur;
    return true;
}

static bool animation_storage_parse_manifest_line(
    AnimationManifestEntry** entries,
    size_t* cap,
    size_t* count,
    AnimationManifestEntry* cur,
    bool* have,
    const char* line,
    size_t llen) {
    if(llen && line[llen - 1] == '\r') llen--;
    if(llen == 0) return true;

    if(llen >= 6 && memcmp(line, "Name: ", 6) == 0) {
        if(*have && !animation_storage_commit_entry(entries, cap, count, cur)) {
            return false;
        }
        memset(cur, 0, sizeof(*cur));
        *have = true;
        size_t nlen = llen - 6;
        if(nlen >= ANIM_MANIFEST_NAME_MAX) nlen = ANIM_MANIFEST_NAME_MAX - 1;
        memcpy(cur->name, line + 6, nlen);
        cur->name[nlen] = '\0';
        return true;
    }

    uint32_t v;
    if(animation_storage_manifest_key(line, llen, "Min butthurt", &v)) {
        cur->min_butthurt = (uint8_t)v;
    } else if(animation_storage_manifest_key(line, llen, "Max butthurt", &v)) {
        cur->max_butthurt = (uint8_t)v;
    } else if(animation_storage_manifest_key(line, llen, "Min level", &v)) {
        cur->min_level = (uint8_t)v;
    } else if(animation_storage_manifest_key(line, llen, "Max level", &v)) {
        cur->max_level = (uint8_t)v;
    } else if(animation_storage_manifest_key(line, llen, "Weight", &v)) {
        cur->weight = (uint8_t)v;
    }
    return true;
}

static bool animation_storage_parse_manifest_file(File* file) {
    AnimationManifestEntry* entries = NULL;
    size_t cap = 0;
    size_t count = 0;
    AnimationManifestEntry cur;
    bool have = false;
    memset(&cur, 0, sizeof(cur));

    char* chunk = malloc(ANIM_MANIFEST_CHUNK);
    if(!chunk) return false;
    char line[ANIM_MANIFEST_LINE_MAX];
    size_t line_len = 0;
    size_t total = 0;
    bool ok = true;

    while(ok && total < ANIM_MANIFEST_FILE_MAX) {
        size_t n = storage_file_read(file, chunk, ANIM_MANIFEST_CHUNK);
        if(n == 0) break;
        if(total + n > ANIM_MANIFEST_FILE_MAX) {
            n = ANIM_MANIFEST_FILE_MAX - total;
        }
        total += n;
        for(size_t i = 0; i < n && ok; i++) {
            char c = chunk[i];
            if(c == '\n') {
                if(!animation_storage_parse_manifest_line(
                       &entries, &cap, &count, &cur, &have, line, line_len)) {
                    ok = false;
                    break;
                }
                line_len = 0;
            } else if(line_len + 1 < sizeof(line)) {
                line[line_len++] = c;
            }
        }
        if(n < ANIM_MANIFEST_CHUNK) break;
    }
    if(ok && line_len) {
        ok = animation_storage_parse_manifest_line(
            &entries, &cap, &count, &cur, &have, line, line_len);
    }
    if(ok && have) {
        ok = animation_storage_commit_entry(&entries, &cap, &count, &cur);
    }
    free(chunk);
    if(!ok) {
        free(entries);
        return false;
    }

    anim_manifest_cache = entries;
    anim_manifest_cache_count = count;
    return count > 0;
}

static bool animation_storage_cache_ensure(Storage* storage) {
    FuriString* dir = furi_string_alloc();
    theme_get_animation_dir(dir);
    const char* d = furi_string_get_cstr(dir);
    if(anim_manifest_cache && !strcmp(anim_manifest_cache_dir, d)) {
        furi_string_free(dir);
        return true;
    }

    uint32_t t0 = furi_get_tick();
    animation_storage_cache_reset();
    strlcpy(anim_manifest_cache_dir, d, sizeof(anim_manifest_cache_dir));

    bool ok = false;
    FuriString* path = furi_string_alloc_printf("%s/%s", d, ANIMATION_MANIFEST_FILE);
    if(storage_sd_status(storage) == FSE_OK) {
        File* file = storage_file_alloc(storage);
        if(storage_file_open(file, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING)) {
            uint64_t size = storage_file_size(file);
            if(size > 0) {
                if(size > ANIM_MANIFEST_FILE_MAX) {
                    FURI_LOG_W(
                        TAG,
                        "Manifest %llu bytes, parsing first %u",
                        size,
                        (unsigned)ANIM_MANIFEST_FILE_MAX);
                }
                ok = animation_storage_parse_manifest_file(file);
            }
            storage_file_close(file);
        }
        storage_file_free(file);
    }
    furi_string_free(path);
    furi_string_free(dir);
    FURI_LOG_I(
        TAG,
        "Manifest cache: %zu entries in %lu ms",
        anim_manifest_cache_count,
        (unsigned long)(furi_get_tick() - t0));
    return ok;
}

static void animation_storage_free_bubbles(BubbleAnimation* animation);
static void animation_storage_free_frames(BubbleAnimation* animation);
static void animation_storage_free_animation(BubbleAnimation** storage_animation);
static BubbleAnimation* animation_storage_load_animation(const char* name);

static bool animation_storage_load_single_manifest_info(
    StorageAnimationManifestInfo* manifest_info,
    const char* name) {
    furi_assert(manifest_info);
    manifest_info->name = NULL;

    Storage* storage = furi_record_open(RECORD_STORAGE);
    if(animation_storage_cache_ensure(storage)) {
        for(size_t i = 0; i < anim_manifest_cache_count; i++) {
            if(!strcmp(anim_manifest_cache[i].name, name)) {
                manifest_info->name = strdup(anim_manifest_cache[i].name);
                manifest_info->min_butthurt = anim_manifest_cache[i].min_butthurt;
                manifest_info->max_butthurt = anim_manifest_cache[i].max_butthurt;
                manifest_info->min_level = anim_manifest_cache[i].min_level;
                manifest_info->max_level = anim_manifest_cache[i].max_level;
                manifest_info->weight = anim_manifest_cache[i].weight;
                furi_record_close(RECORD_STORAGE);
                return true;
            }
        }
        furi_record_close(RECORD_STORAGE);
        return false;
    }

    bool result = false;
    FlipperFormat* file = flipper_format_file_alloc(storage);
    flipper_format_set_strict_mode(file, true);
    FuriString* read_string;
    read_string = furi_string_alloc();
    FuriString* manifest_path = animation_storage_path(ANIMATION_MANIFEST_FILE);

    do {
        uint32_t u32value;
        if(FSE_OK != storage_sd_status(storage)) break;
        if(!flipper_format_file_open_existing(file, furi_string_get_cstr(manifest_path))) break;

        if(!flipper_format_read_header(file, read_string, &u32value)) break;
        if(furi_string_cmp_str(read_string, "Flipper Animation Manifest")) break;

        /* skip other animation names */
        flipper_format_set_strict_mode(file, false);
        while(flipper_format_read_string(file, "Name", read_string) &&
              furi_string_cmp_str(read_string, name))
            ;
        if(furi_string_cmp_str(read_string, name)) break;
        flipper_format_set_strict_mode(file, true);

        manifest_info->name = strdup(furi_string_get_cstr(read_string));

        if(!flipper_format_read_uint32(file, "Min butthurt", &u32value, 1)) break;
        manifest_info->min_butthurt = u32value;
        if(!flipper_format_read_uint32(file, "Max butthurt", &u32value, 1)) break;
        manifest_info->max_butthurt = u32value;
        if(!flipper_format_read_uint32(file, "Min level", &u32value, 1)) break;
        manifest_info->min_level = u32value;
        if(!flipper_format_read_uint32(file, "Max level", &u32value, 1)) break;
        manifest_info->max_level = u32value;
        if(!flipper_format_read_uint32(file, "Weight", &u32value, 1)) break;
        manifest_info->weight = u32value;
        result = true;
    } while(0);

    if(!result && manifest_info->name) {
        free((void*)manifest_info->name);
    }
    furi_string_free(manifest_path);
    furi_string_free(read_string);
    flipper_format_free(file);

    furi_record_close(RECORD_STORAGE);

    return result;
}

static bool animation_storage_entry_is_stock(const char* name) {
    return !strncmp(name, "L1_", 3) || !strncmp(name, "L2_", 3) || !strncmp(name, "L3_", 3);
}

static bool animation_storage_entry_matches(
    const AnimationManifestEntry* entry,
    const DolphinStats* stats) {
    if(stats->level < entry->min_level || stats->level > entry->max_level) {
        return false;
    }
    if(stats->butthurt < entry->min_butthurt || stats->butthurt > entry->max_butthurt) {
        return false;
    }
    return true;
}

static bool animation_storage_list_add_entry(
    StorageAnimationList_t* animation_list,
    const AnimationManifestEntry* entry,
    size_t* added) {
    if(*added >= ANIM_MANIFEST_ACTIVE_MAX) return false;
    StorageAnimation* storage_animation = malloc(sizeof(StorageAnimation));
    storage_animation->external = true;
    storage_animation->animation = NULL;
    storage_animation->manifest_info.name = strdup(entry->name);
    storage_animation->manifest_info.min_butthurt = entry->min_butthurt;
    storage_animation->manifest_info.max_butthurt = entry->max_butthurt;
    storage_animation->manifest_info.min_level = entry->min_level;
    storage_animation->manifest_info.max_level = entry->max_level;
    storage_animation->manifest_info.weight = entry->weight;
    StorageAnimationList_push_back(*animation_list, storage_animation);
    (*added)++;
    return true;
}

void animation_storage_fill_animation_list(StorageAnimationList_t* animation_list) {
    furi_assert(sizeof(StorageAnimationList_t) == sizeof(void*));
    furi_assert(!StorageAnimationList_size(*animation_list));

    Storage* storage = furi_record_open(RECORD_STORAGE);
    Dolphin* dolphin = furi_record_open(RECORD_DOLPHIN);
    DolphinStats stats = dolphin_stats(dolphin);
    furi_record_close(RECORD_DOLPHIN);
    if(animation_storage_cache_ensure(storage)) {
        /* If the matching set is larger than the cap, keep a deterministic
         * selection: official stock first, then exact current-level theme
         * anims, then remaining matches (ranges / Max). File order only
         * decides within each group. */
        size_t added = 0;
        for(size_t i = 0; i < anim_manifest_cache_count && added < ANIM_MANIFEST_ACTIVE_MAX; i++) {
            const AnimationManifestEntry* entry = &anim_manifest_cache[i];
            if(animation_storage_entry_is_stock(entry->name) &&
               animation_storage_entry_matches(entry, &stats)) {
                animation_storage_list_add_entry(animation_list, entry, &added);
            }
        }
        for(size_t i = 0; i < anim_manifest_cache_count && added < ANIM_MANIFEST_ACTIVE_MAX; i++) {
            const AnimationManifestEntry* entry = &anim_manifest_cache[i];
            if(animation_storage_entry_is_stock(entry->name)) continue;
            if(entry->min_level != stats.level || entry->max_level != stats.level) continue;
            if(animation_storage_entry_matches(entry, &stats)) {
                animation_storage_list_add_entry(animation_list, entry, &added);
            }
        }
        for(size_t i = 0; i < anim_manifest_cache_count && added < ANIM_MANIFEST_ACTIVE_MAX; i++) {
            const AnimationManifestEntry* entry = &anim_manifest_cache[i];
            if(animation_storage_entry_is_stock(entry->name)) continue;
            if(entry->min_level == stats.level && entry->max_level == stats.level) continue;
            if(animation_storage_entry_matches(entry, &stats)) {
                animation_storage_list_add_entry(animation_list, entry, &added);
            }
        }
    }

    // add hard-coded animations
    for(size_t i = 0; i < dolphin_internal_size; ++i) {
        StorageAnimationList_push_back(*animation_list, (StorageAnimation*)&dolphin_internal[i]);
    }

    furi_record_close(RECORD_STORAGE);
}

StorageAnimation* animation_storage_find_animation(const char* name) {
    furi_assert(name);
    furi_assert(strlen(name));
    StorageAnimation* storage_animation = NULL;

    for(size_t i = 0; i < dolphin_blocking_size; ++i) {
        if(!strcmp(dolphin_blocking[i].manifest_info.name, name)) {
            storage_animation = (StorageAnimation*)&dolphin_blocking[i];
            break;
        }
    }

    if(!storage_animation) {
        for(size_t i = 0; i < dolphin_internal_size; ++i) {
            if(!strcmp(dolphin_internal[i].manifest_info.name, name)) {
                storage_animation = (StorageAnimation*)&dolphin_internal[i];
                break;
            }
        }
    }

    /* look through external animations */
    if(!storage_animation) {
        storage_animation = malloc(sizeof(StorageAnimation));
        storage_animation->external = true;

        bool result = false;
        result =
            animation_storage_load_single_manifest_info(&storage_animation->manifest_info, name);
        if(result) {
            storage_animation->animation = animation_storage_load_animation(name);
            result = !!storage_animation->animation;
        }
        if(!result) {
            animation_storage_free_storage_animation(&storage_animation);
        }
    }

    return storage_animation;
}

StorageAnimationManifestInfo* animation_storage_get_meta(StorageAnimation* storage_animation) {
    furi_assert(storage_animation);
    return &storage_animation->manifest_info;
}

const BubbleAnimation*
    animation_storage_get_bubble_animation(StorageAnimation* storage_animation) {
    furi_assert(storage_animation);
    animation_storage_cache_animation(storage_animation);
    return storage_animation->animation;
}

void animation_storage_cache_animation(StorageAnimation* storage_animation) {
    furi_assert(storage_animation);

    if(storage_animation->external) {
        if(!storage_animation->animation) {
            storage_animation->animation =
                animation_storage_load_animation(storage_animation->manifest_info.name);
        }
    }
}

static void animation_storage_free_animation(BubbleAnimation** animation) {
    furi_assert(animation);

    if(*animation) {
        animation_storage_free_bubbles(*animation);
        animation_storage_free_frames(*animation);
        if((*animation)->frame_order) {
            free((void*)(*animation)->frame_order);
        }
        free(*animation);
        *animation = NULL;
    }
}

void animation_storage_free_storage_animation(StorageAnimation** storage_animation) {
    furi_assert(storage_animation);
    furi_assert(*storage_animation);

    if((*storage_animation)->external) {
        animation_storage_free_animation((BubbleAnimation**)&(*storage_animation)->animation);

        if((*storage_animation)->manifest_info.name) {
            free((void*)(*storage_animation)->manifest_info.name);
        }
        free(*storage_animation);
    }

    *storage_animation = NULL;
}

static bool animation_storage_cast_align(FuriString* align_str, Align* align) {
    if(!furi_string_cmp(align_str, "Bottom")) {
        *align = AlignBottom;
    } else if(!furi_string_cmp(align_str, "Top")) {
        *align = AlignTop;
    } else if(!furi_string_cmp(align_str, "Left")) {
        *align = AlignLeft;
    } else if(!furi_string_cmp(align_str, "Right")) {
        *align = AlignRight;
    } else if(!furi_string_cmp(align_str, "Center")) {
        *align = AlignCenter;
    } else {
        return false;
    }

    return true;
}

static void animation_storage_free_frames(BubbleAnimation* animation) {
    furi_assert(animation);

    const Icon* icon = &animation->icon_animation;
    for(int i = 0; i < icon->frame_count; ++i) {
        if(icon->frames[i]) {
            free((void*)icon->frames[i]);
        }
    }

    free((void*)icon->frames);
}

static bool animation_storage_load_frames(
    Storage* storage,
    const char* name,
    BubbleAnimation* animation,
    uint32_t* frame_order,
    uint8_t width,
    uint8_t height) {
    uint16_t frame_order_count = animation->passive_frames + animation->active_frames;

    /* The frames should go in order (0...N), without omissions */
    size_t max_frame_count = 0;
    for(int i = 0; i < frame_order_count; ++i) {
        max_frame_count = MAX(max_frame_count, frame_order[i]);
    }

    if((max_frame_count >= frame_order_count) || (max_frame_count >= 256 /* max uint8_t */)) {
        return false;
    }

    Icon* icon = (Icon*)&animation->icon_animation;
    FURI_CONST_ASSIGN(icon->frame_count, max_frame_count + 1);
    FURI_CONST_ASSIGN(icon->frame_rate, 0);
    FURI_CONST_ASSIGN(icon->height, height);
    FURI_CONST_ASSIGN(icon->width, width);
    icon->frames = malloc(sizeof(const uint8_t*) * icon->frame_count);

    bool frames_ok = false;
    File* file = storage_file_alloc(storage);
    FileInfo file_info;
    FuriString* filename;
    filename = furi_string_alloc();
    FuriString* animation_dir = furi_string_alloc();
    theme_get_animation_dir(animation_dir);
    size_t max_filesize = ROUND_UP_TO(width, 8) * height + 1;

    for(int i = 0; i < icon->frame_count; ++i) {
        frames_ok = false;
        furi_string_printf(
            filename, "%s/%s/frame_%d.bm", furi_string_get_cstr(animation_dir), name, i);

        if(storage_common_stat(storage, furi_string_get_cstr(filename), &file_info) != FSE_OK)
            break;
        if(file_info.size > max_filesize) {
            FURI_LOG_E(
                TAG,
                "Filesize %llu, max: %zu (width %u, height %u)",
                file_info.size,
                max_filesize,
                width,
                height);
            break;
        }
        if(file_info.size == 0) {
            FURI_LOG_E(TAG, "Empty frame \'%s\'", furi_string_get_cstr(filename));
            break;
        }
        if(!storage_file_open(
               file, furi_string_get_cstr(filename), FSAM_READ, FSOM_OPEN_EXISTING)) {
            FURI_LOG_E(TAG, "Can't open file \'%s\'", furi_string_get_cstr(filename));
            break;
        }

        FURI_CONST_ASSIGN_PTR(icon->frames[i], malloc(file_info.size));
        if(storage_file_read(file, (void*)icon->frames[i], file_info.size) != file_info.size) {
            FURI_LOG_E(TAG, "Read failed: \'%s\'", furi_string_get_cstr(filename));
            break;
        }
        storage_file_close(file);
        frames_ok = true;
    }

    if(!frames_ok) {
        FURI_LOG_E(
            TAG,
            "Load \'%s\' failed, %ux%u, size: %llu",
            furi_string_get_cstr(filename),
            width,
            height,
            file_info.size);
        animation_storage_free_frames(animation);
    } else {
        furi_check(animation->icon_animation.frames);
        for(int i = 0; i < animation->icon_animation.frame_count; ++i) {
            furi_check(animation->icon_animation.frames[i]);
        }
    }

    storage_file_free(file);
    furi_string_free(animation_dir);
    furi_string_free(filename);

    return frames_ok;
}

static bool animation_storage_load_bubbles(BubbleAnimation* animation, FlipperFormat* ff) {
    uint32_t u32value;
    FuriString* str;
    str = furi_string_alloc();
    bool success = false;
    furi_assert(!animation->frame_bubble_sequences);

    do {
        if(!flipper_format_read_uint32(ff, "Bubble slots", &u32value, 1)) break;
        if(u32value > 20) break;
        animation->frame_bubble_sequences_count = u32value;
        if(animation->frame_bubble_sequences_count == 0) {
            success = true;
            break;
        }
        animation->frame_bubble_sequences =
            malloc(sizeof(FrameBubble*) * animation->frame_bubble_sequences_count);

        int32_t current_slot = 0;
        for(int i = 0; i < animation->frame_bubble_sequences_count; ++i) {
            FURI_CONST_ASSIGN_PTR(
                animation->frame_bubble_sequences[i], malloc(sizeof(FrameBubble)));
        }

        const FrameBubble* bubble = animation->frame_bubble_sequences[0];
        int8_t index = -1;
        for(;;) {
            if(!flipper_format_read_int32(ff, "Slot", &current_slot, 1)) break;
            if((current_slot != 0) && (index == -1)) break;

            if(current_slot == index) {
                FURI_CONST_ASSIGN_PTR(bubble->next_bubble, malloc(sizeof(FrameBubble)));
                bubble = bubble->next_bubble;
            } else if(current_slot == index + 1) {
                ++index;
                bubble = animation->frame_bubble_sequences[index];
            } else {
                /* slots have to start from 0, be ascending sorted, and
                 * have exact number of slots as specified in "Bubble slots" */
                break;
            }
            if(index >= animation->frame_bubble_sequences_count) break;

            if(!flipper_format_read_uint32(ff, "X", &u32value, 1)) break;
            FURI_CONST_ASSIGN(bubble->bubble.x, u32value);
            if(!flipper_format_read_uint32(ff, "Y", &u32value, 1)) break;
            FURI_CONST_ASSIGN(bubble->bubble.y, u32value);

            if(!flipper_format_read_string(ff, "Text", str)) break;
            if(furi_string_size(str) > 100) break;

            furi_string_replace_all(str, "\\n", "\n");

            FURI_CONST_ASSIGN_PTR(bubble->bubble.text, strdup(furi_string_get_cstr(str)));

            if(!flipper_format_read_string(ff, "AlignH", str)) break;
            if(!animation_storage_cast_align(str, (Align*)&bubble->bubble.align_h)) break;
            if(!flipper_format_read_string(ff, "AlignV", str)) break;
            if(!animation_storage_cast_align(str, (Align*)&bubble->bubble.align_v)) break;

            if(!flipper_format_read_uint32(ff, "StartFrame", &u32value, 1)) break;
            FURI_CONST_ASSIGN(bubble->start_frame, u32value);
            if(!flipper_format_read_uint32(ff, "EndFrame", &u32value, 1)) break;
            FURI_CONST_ASSIGN(bubble->end_frame, u32value);
        }
        success = (index + 1) == animation->frame_bubble_sequences_count;
    } while(0);

    if(!success) {
        if(animation->frame_bubble_sequences) {
            FURI_LOG_E(TAG, "Failed to load animation bubbles");
            animation_storage_free_bubbles(animation);
        }
    }

    furi_string_free(str);
    return success;
}

static BubbleAnimation* animation_storage_load_animation(const char* name) {
    furi_assert(name);
    BubbleAnimation* animation = malloc(sizeof(BubbleAnimation));

    uint32_t height = 0;
    uint32_t width = 0;
    uint32_t* u32array = NULL;
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);
    /* Forbid skipping fields */
    flipper_format_set_strict_mode(ff, true);
    FuriString* str;
    str = furi_string_alloc();
    animation->frame_bubble_sequences = NULL;

    bool success = false;
    do {
        uint32_t u32value;

        if(FSE_OK != storage_sd_status(storage)) break;

        theme_get_animation_dir(str);
        furi_string_cat_printf(str, "/%s/" ANIMATION_META_FILE, name);
        if(!flipper_format_file_open_existing(ff, furi_string_get_cstr(str))) break;
        if(!flipper_format_read_header(ff, str, &u32value)) break;
        if(furi_string_cmp_str(str, "Flipper Animation")) break;

        if(!flipper_format_read_uint32(ff, "Width", &width, 1)) break;
        if(!flipper_format_read_uint32(ff, "Height", &height, 1)) break;

        if(!flipper_format_read_uint32(ff, "Passive frames", &u32value, 1)) break;
        animation->passive_frames = u32value;
        if(!flipper_format_read_uint32(ff, "Active frames", &u32value, 1)) break;
        animation->active_frames = u32value;

        uint8_t frames = animation->passive_frames + animation->active_frames;
        uint32_t count = 0;
        if(!flipper_format_get_value_count(ff, "Frames order", &count)) break;
        if(count != frames) {
            FURI_LOG_E(TAG, "Error loading animation: frames order");
            break;
        }
        u32array = malloc(sizeof(uint32_t) * frames);
        if(!flipper_format_read_uint32(ff, "Frames order", u32array, frames)) break;
        animation->frame_order = malloc(sizeof(uint8_t) * frames);
        for(int i = 0; i < frames; ++i) {
            FURI_CONST_ASSIGN(animation->frame_order[i], u32array[i]);
        }

        /* passive and active frames must be loaded up to this point */
        if(!animation_storage_load_frames(storage, name, animation, u32array, width, height))
            break;

        if(!flipper_format_read_uint32(ff, "Active cycles", &u32value, 1)) break; //-V779
        animation->active_cycles = u32value;
        if(!flipper_format_read_uint32(ff, "Frame rate", &u32value, 1)) break;
        FURI_CONST_ASSIGN(animation->icon_animation.frame_rate, u32value);
        if(!flipper_format_read_uint32(ff, "Duration", &u32value, 1)) break;
        animation->duration = u32value;
        if(!flipper_format_read_uint32(ff, "Active cooldown", &u32value, 1)) break;
        animation->active_cooldown = u32value;

        if(!animation_storage_load_bubbles(animation, ff)) break;
        success = true;
    } while(0);

    furi_string_free(str);
    flipper_format_free(ff);
    if(u32array) {
        free(u32array);
    }

    if(!success) { //-V547
        if(animation->frame_order) {
            free((void*)animation->frame_order);
        }
        free(animation);
        animation = NULL;
    }

    return animation;
}

static void animation_storage_free_bubbles(BubbleAnimation* animation) {
    if(!animation->frame_bubble_sequences) return;

    for(int i = 0; i < animation->frame_bubble_sequences_count;) {
        const FrameBubble* const* bubble = &animation->frame_bubble_sequences[i];

        if((*bubble) == NULL) break;

        while((*bubble)->next_bubble != NULL) {
            bubble = &(*bubble)->next_bubble;
        }

        if((*bubble)->bubble.text) {
            free((void*)(*bubble)->bubble.text);
        }
        if((*bubble) == animation->frame_bubble_sequences[i]) {
            ++i;
        }
        free((void*)*bubble);
        FURI_CONST_ASSIGN_PTR(*bubble, NULL);
    }
    free((void*)animation->frame_bubble_sequences);
    animation->frame_bubble_sequences = NULL;
}
