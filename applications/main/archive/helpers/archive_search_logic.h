#pragma once
/**
 * Pure rules of the Archive file search (no Furi, no storage), header-only so the firmware and
 * the host tests (applications_user/droplul_pack/tests/host) share the exact same code.
 *
 * Every hit costs heap (a list entry plus its path), and the search runs on top of whatever the
 * Archive and its file browser already hold. It therefore stops at a fixed number of hits, and
 * earlier when the heap runs low, instead of running the Flipper out of memory.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define ARCHIVE_SEARCH_MAX_RESULTS   120U
#define ARCHIVE_SEARCH_MIN_FREE_HEAP (48U * 1024U)

typedef enum {
    ArchiveSearchVerdictAdd, /**< room for one more hit */
    ArchiveSearchVerdictTooMany, /**< hit cap reached: stop, tell the user to refine */
    ArchiveSearchVerdictLowMemory, /**< heap below the floor: stop, tell the user to refine */
} ArchiveSearchVerdict;

/** Decide whether a further hit may be added, given the hits so far and the free heap. */
static inline ArchiveSearchVerdict archive_search_logic_verdict(uint32_t hits, size_t free_heap) {
    if(hits >= ARCHIVE_SEARCH_MAX_RESULTS) return ArchiveSearchVerdictTooMany;
    if(free_heap < ARCHIVE_SEARCH_MIN_FREE_HEAP) return ArchiveSearchVerdictLowMemory;
    return ArchiveSearchVerdictAdd;
}

/** True for the SD paths that are never searched: animation and theme packs. */
static inline bool archive_search_logic_is_excluded(const char* path) {
    static const char* const excluded[] = {"/ext/dolphin", "/ext/dolphin_themes"};
    for(size_t i = 0; i < sizeof(excluded) / sizeof(excluded[0]); i++) {
        size_t len = strlen(excluded[i]);
        if(strncmp(path, excluded[i], len) == 0 && (path[len] == '\0' || path[len] == '/')) {
            return true;
        }
    }
    return false;
}
