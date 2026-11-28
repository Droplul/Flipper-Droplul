#pragma once
/**
 * Pure (no Furi, no storage) helpers for the SD dolphin manifest:
 * chunked parsing and the idle-list selection order.
 *
 * Kept header-only and dependency-free so the exact firmware code can also be
 * compiled and tested on a host (see applications_user/droplul_pack/tests/host).
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ANIM_MANIFEST_NAME_MAX   32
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

/** Read callback: returns the number of bytes read (0 = end of file). */
typedef size_t (*AnimationManifestReadFn)(void* context, void* buffer, size_t size);

static inline bool
    animation_manifest_key(const char* line, size_t len, const char* key, uint32_t* out) {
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

static inline bool animation_manifest_commit_entry(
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

static inline bool animation_manifest_parse_line(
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
        if(*have && !animation_manifest_commit_entry(entries, cap, count, cur)) {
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
    if(animation_manifest_key(line, llen, "Min butthurt", &v)) {
        cur->min_butthurt = (uint8_t)v;
    } else if(animation_manifest_key(line, llen, "Max butthurt", &v)) {
        cur->max_butthurt = (uint8_t)v;
    } else if(animation_manifest_key(line, llen, "Min level", &v)) {
        cur->min_level = (uint8_t)v;
    } else if(animation_manifest_key(line, llen, "Max level", &v)) {
        cur->max_level = (uint8_t)v;
    } else if(animation_manifest_key(line, llen, "Weight", &v)) {
        cur->weight = (uint8_t)v;
    }
    return true;
}

/**
 * Parse a manifest in ANIM_MANIFEST_CHUNK pieces, reading at most `max_bytes`.
 *
 * When the file is longer than `max_bytes` the data is cut off. The cut can fall
 * in the middle of a line or an entry, so the (possibly incomplete) last line and
 * last entry are dropped and `*truncated` is set; callers should log it.
 *
 * @param entries_out  malloc'ed array on success (free with free()), else NULL
 * @return true when at least one entry was parsed
 */
static inline bool animation_manifest_parse(
    AnimationManifestReadFn read,
    void* context,
    size_t max_bytes,
    AnimationManifestEntry** entries_out,
    size_t* count_out,
    bool* truncated) {
    AnimationManifestEntry* entries = NULL;
    size_t cap = 0;
    size_t count = 0;
    AnimationManifestEntry cur;
    bool have = false;
    bool cut = false;
    memset(&cur, 0, sizeof(cur));
    *entries_out = NULL;
    *count_out = 0;
    if(truncated) *truncated = false;

    char* chunk = malloc(ANIM_MANIFEST_CHUNK);
    if(!chunk) return false;
    char line[ANIM_MANIFEST_LINE_MAX];
    size_t line_len = 0;
    size_t total = 0;
    bool ok = true;

    while(ok && total < max_bytes) {
        size_t n = read(context, chunk, ANIM_MANIFEST_CHUNK);
        if(n == 0) break;
        if(total + n > max_bytes) {
            n = max_bytes - total;
            cut = true;
        }
        total += n;
        for(size_t i = 0; i < n && ok; i++) {
            char c = chunk[i];
            if(c == '\n') {
                if(!animation_manifest_parse_line(
                       &entries, &cap, &count, &cur, &have, line, line_len)) {
                    ok = false;
                    break;
                }
                line_len = 0;
            } else if(line_len + 1 < sizeof(line)) {
                line[line_len++] = c;
            }
        }
        if(cut || n < ANIM_MANIFEST_CHUNK) break;
    }
    /* Exactly max_bytes read: is there more data behind it? */
    if(ok && !cut && total >= max_bytes && read(context, chunk, 1) > 0) cut = true;

    if(cut) {
        /* The tail is incomplete: never trust the last line or the last entry. */
        line_len = 0;
        have = false;
    }
    if(ok && line_len) {
        ok = animation_manifest_parse_line(&entries, &cap, &count, &cur, &have, line, line_len);
    }
    if(ok && have) {
        ok = animation_manifest_commit_entry(&entries, &cap, &count, &cur);
    }
    free(chunk);
    if(!ok) {
        free(entries);
        return false;
    }

    *entries_out = entries;
    *count_out = count;
    if(truncated) *truncated = cut;
    return count > 0;
}

static inline bool animation_manifest_entry_is_stock(const char* name) {
    return !strncmp(name, "L1_", 3) || !strncmp(name, "L2_", 3) || !strncmp(name, "L3_", 3);
}

static inline bool animation_manifest_entry_matches(
    const AnimationManifestEntry* entry,
    uint32_t level,
    uint32_t butthurt) {
    if(level < entry->min_level || level > entry->max_level) return false;
    if(butthurt < entry->min_butthurt || butthurt > entry->max_butthurt) return false;
    return true;
}

/**
 * Choose which manifest entries go into the idle list, at most `cap`.
 * Order: official stock first, then themed animations made for exactly the
 * current level, then every other match (level ranges, Max). File order only
 * decides within each group.
 *
 * @param indices  receives entry indexes, room for `cap` values
 * @return number of selected entries
 */
static inline size_t animation_manifest_select(
    const AnimationManifestEntry* entries,
    size_t count,
    uint32_t level,
    uint32_t butthurt,
    size_t cap,
    size_t* indices) {
    size_t added = 0;
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* entry = &entries[i];
        if(animation_manifest_entry_is_stock(entry->name) &&
           animation_manifest_entry_matches(entry, level, butthurt)) {
            indices[added++] = i;
        }
    }
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* entry = &entries[i];
        if(animation_manifest_entry_is_stock(entry->name)) continue;
        if(entry->min_level != level || entry->max_level != level) continue;
        if(animation_manifest_entry_matches(entry, level, butthurt)) indices[added++] = i;
    }
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* entry = &entries[i];
        if(animation_manifest_entry_is_stock(entry->name)) continue;
        if(entry->min_level == level && entry->max_level == level) continue;
        if(animation_manifest_entry_matches(entry, level, butthurt)) indices[added++] = i;
    }
    return added;
}
