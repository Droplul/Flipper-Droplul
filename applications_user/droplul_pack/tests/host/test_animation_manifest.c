/* Host tests: dolphin manifest parsing (chunking, 48 KB cut-off) and idle-list order. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_test.h"
#include "animation_manifest.h"

typedef struct {
    const char* data;
    size_t size;
    size_t pos;
    size_t max_read; /* simulate a reader that returns at most this many bytes per call */
} MemReader;

static size_t mem_read(void* context, void* buffer, size_t size) {
    MemReader* r = context;
    size_t left = r->size - r->pos;
    size_t n = size < left ? size : left;
    if(r->max_read && n > r->max_read) n = r->max_read;
    memcpy(buffer, r->data + r->pos, n);
    r->pos += n;
    return n;
}

static bool parse(
    const char* data,
    size_t size,
    AnimationManifestEntry** e,
    size_t* count,
    bool* truncated) {
    MemReader r = {data, size, 0, 0};
    return animation_manifest_parse(mem_read, &r, ANIM_MANIFEST_FILE_MAX, e, count, truncated);
}

static const char* sample = "Filetype: Flipper Animation Manifest\n"
                            "Version: 1\n"
                            "\n"
                            "Name: L1_Tv_128x47\n"
                            "Min butthurt: 0\n"
                            "Max butthurt: 14\n"
                            "Min level: 1\n"
                            "Max level: 3\n"
                            "Weight: 3\n"
                            "\n"
                            "Name: Alien_L1\n"
                            "Min butthurt: 0\n"
                            "Max butthurt: 14\n"
                            "Min level: 1\n"
                            "Max level: 1\n"
                            "Weight: 5\n";

static void test_parse_basic(void) {
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    bool cut = true;
    CHECK(parse(sample, strlen(sample), &e, &n, &cut));
    CHECK_EQ(n, 2);
    CHECK(!cut);
    CHECK_STR(e[0].name, "L1_Tv_128x47");
    CHECK_EQ(e[0].max_butthurt, 14);
    CHECK_EQ(e[0].min_level, 1);
    CHECK_EQ(e[0].max_level, 3);
    CHECK_EQ(e[0].weight, 3);
    CHECK_STR(e[1].name, "Alien_L1");
    CHECK_EQ(e[1].weight, 5);
    free(e);
}

static void test_parse_chunk_boundaries(void) {
    /* A line split across 256-byte chunks, and readers that return short reads
     * in the middle of the file, must not change the result. */
    for(size_t pad = 0; pad < 260; pad += 7) {
        char* buf = malloc(strlen(sample) + 2048);
        size_t off = 0;
        /* leading comment of `pad` bytes shifts every later line over the chunk edges */
        buf[off++] = '#';
        for(size_t i = 1; i < pad; i++)
            buf[off++] = 'x';
        buf[off++] = '\n';
        memcpy(buf + off, sample, strlen(sample));
        off += strlen(sample);
        AnimationManifestEntry* e = NULL;
        size_t n = 0;
        bool cut = false;
        CHECK(parse(buf, off, &e, &n, &cut));
        CHECK_EQ(n, 2);
        CHECK(!cut);
        if(n == 2) {
            CHECK_STR(e[1].name, "Alien_L1");
            CHECK_EQ(e[1].weight, 5);
        }
        free(e);
        free(buf);
    }
}

static void test_parse_crlf_and_no_trailing_newline(void) {
    const char* m = "Name: A\r\nMin level: 1\r\nMax level: 2\r\nWeight: 7";
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    CHECK(parse(m, strlen(m), &e, &n, NULL));
    CHECK_EQ(n, 1);
    CHECK_STR(e[0].name, "A");
    CHECK_EQ(e[0].min_level, 1);
    CHECK_EQ(e[0].max_level, 2);
    CHECK_EQ(e[0].weight, 7); /* last line without newline still counted */
    free(e);
}

static void test_parse_limits_and_garbage(void) {
    /* name longer than the field is clamped, an over-long line is cut, junk ignored */
    char m[600];
    size_t off = 0;
    off += snprintf(m + off, sizeof(m) - off, "Name: ");
    for(int i = 0; i < 100; i++)
        m[off++] = 'n';
    off += snprintf(m + off, sizeof(m) - off, "\nMin level: 2\nJunk line without colon\n");
    off += snprintf(m + off, sizeof(m) - off, "Weight: abc\nMax level: 9\n");
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    CHECK(parse(m, off, &e, &n, NULL));
    CHECK_EQ(n, 1);
    CHECK_EQ(strlen(e[0].name), ANIM_MANIFEST_NAME_MAX - 1);
    CHECK_EQ(e[0].min_level, 2);
    CHECK_EQ(e[0].max_level, 9);
    CHECK_EQ(e[0].weight, 0); /* not a number: ignored */
    free(e);

    /* no entries at all */
    const char* none = "Filetype: Flipper Animation Manifest\nVersion: 1\n";
    CHECK(!parse(none, strlen(none), &e, &n, NULL));
    CHECK(e == NULL);
    CHECK(!parse("", 0, &e, &n, NULL));
}

/* Build a manifest with `entries` entries; returns malloc'ed text. */
static char* make_manifest(size_t entries, size_t* size_out) {
    size_t cap = entries * 160 + 128;
    char* b = malloc(cap);
    size_t off = snprintf(b, cap, "Filetype: Flipper Animation Manifest\nVersion: 1\n\n");
    for(size_t i = 0; i < entries; i++) {
        off += snprintf(
            b + off,
            cap - off,
            "Name: Theme_%04zu_L%zu\nMin butthurt: 0\nMax butthurt: 14\nMin level: %zu\nMax level: %zu\nWeight: 3\n\n",
            i,
            i % 3 + 1,
            i % 3 + 1,
            i % 3 + 1);
    }
    *size_out = off;
    return b;
}

static void test_truncation_at_48k(void) {
    /* 600 entries is far beyond 48 KB */
    size_t size = 0;
    char* m = make_manifest(600, &size);
    CHECK(size > ANIM_MANIFEST_FILE_MAX);
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    bool cut = false;
    CHECK(parse(m, size, &e, &n, &cut));
    CHECK(cut); /* firmware logs FURI_LOG_W on this flag */
    CHECK(n > 0 && n < 600);
    /* every entry we kept is complete and in file order: the cut entry is dropped */
    for(size_t i = 0; i < n; i++) {
        char expect[ANIM_MANIFEST_NAME_MAX];
        snprintf(expect, sizeof(expect), "Theme_%04zu_L%zu", i, i % 3 + 1);
        CHECK_STR(e[i].name, expect);
        CHECK_EQ(e[i].min_level, i % 3 + 1);
        CHECK_EQ(e[i].max_level, i % 3 + 1);
        CHECK_EQ(e[i].max_butthurt, 14);
        CHECK_EQ(e[i].weight, 3);
    }
    free(e);
    free(m);
}

static void test_exact_limit_not_truncated(void) {
    /* a file of exactly ANIM_MANIFEST_FILE_MAX bytes is complete; one byte more is cut */
    size_t size = 0;
    char* m = make_manifest(400, &size);
    CHECK(size < ANIM_MANIFEST_FILE_MAX);
    size_t total = ANIM_MANIFEST_FILE_MAX + 1;
    char* big = malloc(total);
    memset(big, '\n', total);
    memcpy(big, m, size); /* real entries first, then blank lines */
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    bool cut = true;
    CHECK(parse(big, ANIM_MANIFEST_FILE_MAX, &e, &n, &cut));
    CHECK(!cut);
    CHECK_EQ(n, 400);
    free(e);
    CHECK(parse(big, ANIM_MANIFEST_FILE_MAX + 1, &e, &n, &cut));
    CHECK(cut);
    CHECK_EQ(n, 399); /* conservative: the last entry before a cut is always dropped */
    free(e);
    free(big);
    free(m);
}

static void test_400_entry_manifest_fits(void) {
    size_t size = 0;
    char* m = make_manifest(400, &size);
    AnimationManifestEntry* e = NULL;
    size_t n = 0;
    bool cut = true;
    CHECK(parse(m, size, &e, &n, &cut));
    CHECK(!cut);
    CHECK_EQ(n, 400);
    free(e);
    free(m);
}

/* ---- selection order -------------------------------------------------- */

/* Reference: the selection loops exactly as shipped in v3.1 (5ae55b9). */
static size_t reference_select(
    const AnimationManifestEntry* entries,
    size_t count,
    uint32_t level,
    uint32_t butthurt,
    size_t cap,
    size_t* out) {
#define IS_STOCK(name) \
    (!strncmp(name, "L1_", 3) || !strncmp(name, "L2_", 3) || !strncmp(name, "L3_", 3))
#define MATCHES(en)                                                                           \
    (!(level < (en)->min_level || level > (en)->max_level || butthurt < (en)->min_butthurt || \
       butthurt > (en)->max_butthurt))
    size_t added = 0;
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* en = &entries[i];
        if(IS_STOCK(en->name) && MATCHES(en)) out[added++] = i;
    }
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* en = &entries[i];
        if(IS_STOCK(en->name)) continue;
        if(en->min_level != level || en->max_level != level) continue;
        if(MATCHES(en)) out[added++] = i;
    }
    for(size_t i = 0; i < count && added < cap; i++) {
        const AnimationManifestEntry* en = &entries[i];
        if(IS_STOCK(en->name)) continue;
        if(en->min_level == level && en->max_level == level) continue;
        if(MATCHES(en)) out[added++] = i;
    }
    return added;
}

static void set_entry(
    AnimationManifestEntry* e,
    const char* name,
    uint8_t min_l,
    uint8_t max_l,
    uint8_t min_b,
    uint8_t max_b) {
    memset(e, 0, sizeof(*e));
    snprintf(e->name, sizeof(e->name), "%s", name);
    e->min_level = min_l;
    e->max_level = max_l;
    e->min_butthurt = min_b;
    e->max_butthurt = max_b;
    e->weight = 3;
}

static void test_select_order_groups(void) {
    AnimationManifestEntry e[6];
    set_entry(&e[0], "Alien_Max", 1, 30, 0, 14); /* range match   -> group 3 */
    set_entry(&e[1], "Alien_L2", 2, 2, 0, 14); /* other level   -> no match */
    set_entry(&e[2], "Alien_L1", 1, 1, 0, 14); /* exact level   -> group 2 */
    set_entry(&e[3], "L1_Tv_128x47", 1, 3, 0, 14); /* stock         -> group 1 */
    set_entry(&e[4], "L2_Furippa", 2, 3, 0, 14); /* stock, no level-1 match */
    set_entry(&e[5], "Cat_L1", 1, 1, 5, 14); /* butthurt 5..14 -> no match at 0 */
    size_t idx[8];
    size_t n = animation_manifest_select(e, 6, 1, 0, 8, idx);
    CHECK_EQ(n, 3);
    CHECK_EQ(idx[0], 3);
    CHECK_EQ(idx[1], 2);
    CHECK_EQ(idx[2], 0);
    /* butthurt 7 additionally matches Cat_L1 (exact level, group 2, file order) */
    n = animation_manifest_select(e, 6, 1, 7, 8, idx);
    CHECK_EQ(n, 4);
    CHECK_EQ(idx[0], 3);
    CHECK_EQ(idx[1], 2);
    CHECK_EQ(idx[2], 5);
    CHECK_EQ(idx[3], 0);
}

static void test_select_cap_keeps_stock_first(void) {
    /* 200 themed exact-level entries come BEFORE 10 stock entries in the file;
     * with a cap of 150 all stock must still be in the list. */
    enum {
        THEMED = 200,
        STOCK = 10
    };
    AnimationManifestEntry* e = calloc(THEMED + STOCK, sizeof(*e));
    for(int i = 0; i < THEMED; i++) {
        char name[32];
        snprintf(name, sizeof(name), "T%03d_L1", i);
        set_entry(&e[i], name, 1, 1, 0, 14);
    }
    for(int i = 0; i < STOCK; i++) {
        char name[32];
        snprintf(name, sizeof(name), "L1_Stock%d", i);
        set_entry(&e[THEMED + i], name, 1, 3, 0, 14);
    }
    size_t idx[ANIM_MANIFEST_ACTIVE_MAX];
    size_t n = animation_manifest_select(e, THEMED + STOCK, 1, 0, ANIM_MANIFEST_ACTIVE_MAX, idx);
    CHECK_EQ(n, ANIM_MANIFEST_ACTIVE_MAX);
    for(int i = 0; i < STOCK; i++)
        CHECK_EQ(idx[i], (size_t)(THEMED + i));
    CHECK_EQ(idx[STOCK], 0); /* then themed in file order */
    CHECK_EQ(idx[ANIM_MANIFEST_ACTIVE_MAX - 1], (size_t)(ANIM_MANIFEST_ACTIVE_MAX - STOCK - 1));
    /* never selects the same entry twice */
    for(size_t i = 0; i < n; i++)
        for(size_t j = i + 1; j < n; j++)
            CHECK(idx[i] != idx[j]);
    free(e);
}

static unsigned rng_state = 12345;
static unsigned rnd(void) {
    rng_state = rng_state * 1103515245u + 12345u;
    return (rng_state >> 16) & 0x7FFF;
}

static void test_select_matches_reference(void) {
    /* randomized comparison with the original loops, many shapes and caps */
    const char* prefixes[] = {"L1_", "L2_", "L3_", "Cat_", "Dino_", "X"};
    for(int round = 0; round < 300; round++) {
        size_t count = rnd() % 400;
        AnimationManifestEntry* e = calloc(count + 1, sizeof(*e));
        for(size_t i = 0; i < count; i++) {
            char name[32];
            snprintf(name, sizeof(name), "%s%zu", prefixes[rnd() % 6], i);
            uint8_t lo = rnd() % 4;
            uint8_t hi = lo + rnd() % 4;
            uint8_t blo = rnd() % 15;
            uint8_t bhi = blo + rnd() % 8;
            set_entry(&e[i], name, lo, hi, blo, bhi);
        }
        uint32_t level = rnd() % 5;
        uint32_t butthurt = rnd() % 15;
        size_t cap = 1 + rnd() % 200;
        size_t* a = calloc(cap, sizeof(size_t));
        size_t* b = calloc(cap, sizeof(size_t));
        size_t na = animation_manifest_select(e, count, level, butthurt, cap, a);
        size_t nb = reference_select(e, count, level, butthurt, cap, b);
        CHECK_EQ(na, nb);
        if(na == nb) CHECK(memcmp(a, b, na * sizeof(size_t)) == 0);
        CHECK(na <= cap);
        free(a);
        free(b);
        free(e);
    }
}

static void test_shipped_manifest_files(void) {
    /* every manifest of the SD pack parses completely and fits the cap rules */
    const char* files[] = {
        "manifest_stock-plus-mix_182.txt",
        "manifest_dolphin-only_200.txt",
        "manifest_stock-plus-L1_82.txt",
        "manifest_stock-plus-L2_82.txt",
        "manifest_stock-plus-L3_82.txt",
        "manifest_stock-only_32.txt"};
    const size_t expect[] = {182, 200, 82, 82, 82, 32};
    for(size_t f = 0; f < 6; f++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", MANIFEST_DIR, files[f]);
        FILE* fp = fopen(path, "rb");
        CHECK(fp != NULL);
        if(!fp) continue;
        fseek(fp, 0, SEEK_END);
        long size = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        char* data = malloc((size_t)size + 1);
        CHECK_EQ((long)fread(data, 1, (size_t)size, fp), size);
        fclose(fp);
        AnimationManifestEntry* e = NULL;
        size_t n = 0;
        bool cut = true;
        CHECK(parse(data, (size_t)size, &e, &n, &cut));
        CHECK(!cut);
        CHECK_EQ(n, expect[f]);
        free(e);
        free(data);
    }
}

int main(void) {
    RUN(test_parse_basic);
    RUN(test_parse_chunk_boundaries);
    RUN(test_parse_crlf_and_no_trailing_newline);
    RUN(test_parse_limits_and_garbage);
    RUN(test_truncation_at_48k);
    RUN(test_exact_limit_not_truncated);
    RUN(test_400_entry_manifest_fits);
    RUN(test_select_order_groups);
    RUN(test_select_cap_keeps_stock_first);
    RUN(test_select_matches_reference);
    RUN(test_shipped_manifest_files);
    HOST_TEST_DONE();
}
