/* Host tests: theme display-name fitting and sound-theme note clamp. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_test.h"
#include "theme_logic.h"

#define SOUND_THEME_NOTES_MAX 48 /* keep in sync with sound_theme.c */

static void test_clamp_count_math(void) {
    CHECK_EQ(theme_logic_sound_clamp_count(0, 48), 0);
    CHECK_EQ(theme_logic_sound_clamp_count(1, 48), 0); /* lone value is no pair */
    CHECK_EQ(theme_logic_sound_clamp_count(2, 48), 2);
    CHECK_EQ(theme_logic_sound_clamp_count(3, 48), 2); /* odd tail dropped */
    CHECK_EQ(theme_logic_sound_clamp_count(64, 48), 64); /* 32 notes (all shipped packs) */
    CHECK_EQ(theme_logic_sound_clamp_count(95, 48), 94);
    CHECK_EQ(theme_logic_sound_clamp_count(96, 48), 96); /* exactly 48 notes: untouched */
    CHECK_EQ(theme_logic_sound_clamp_count(97, 48), 96);
    CHECK_EQ(theme_logic_sound_clamp_count(98, 48), 96); /* 49 notes -> 48 */
    CHECK_EQ(theme_logic_sound_clamp_count(120, 48), 96); /* 60 notes -> 48 */
    CHECK_EQ(theme_logic_sound_clamp_count(100000, 48), 96);
    CHECK_EQ(theme_logic_sound_clamp_count(0xFFFFFFFFu, 48), 96);
    CHECK_EQ(theme_logic_sound_clamp_count(50, 16), 32);
}

static void test_sound_count_usable(void) {
    CHECK(!theme_logic_sound_count_usable(0));
    CHECK(!theme_logic_sound_count_usable(1));
    CHECK(theme_logic_sound_count_usable(2));
    CHECK(theme_logic_sound_count_usable(96));
}

static void fit(const char* in, size_t out_size, size_t max_chars, const char* expect, bool cut) {
    char out[64];
    memset(out, 'X', sizeof(out));
    bool r = theme_logic_fit_name(in, out, out_size, max_chars);
    CHECK_STR(out, expect);
    CHECK(r == cut);
}

static void test_fit_name(void) {
    fit("Kat", 29, 7, "Kat", false);
    fit("Kasteel", 29, 7, "Kasteel", false); /* exactly 7: kept */
    fit("Tovenaar", 29, 7, "Tovenaa", true);
    fit("Dinosaurus", 29, 7, "Dinosau", true);
    fit("", 29, 7, "", false);
    fit("Radio / RF", 29, 7, "Radio /", true);
    fit("Ab      Cd", 29, 7, "Ab", true); /* cut leaves only trailing spaces: trimmed */
    fit("Ruimte ", 29, 7, "Ruimte", false); /* 7 chars incl. trailing space: trimmed */
    /* UTF-8: 2-byte chars count as one character and are never split */
    fit("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9",
        29,
        7,
        "\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9",
        true);
    /* output buffer smaller than max_chars: byte-bounded, still whole characters */
    fit("\xC3\xA9\xC3\xA9\xC3\xA9", 4, 7, "\xC3\xA9", true);
    fit("abcdef", 4, 7, "abc", true);
    /* broken UTF-8 (lead byte then NUL / non-continuation) must not overrun */
    fit("ab\xE2", 29, 7, "ab\xE2", false);
    fit("ab\xE2z", 29, 7, "ab\xE2z", false);
    char one[1] = {'X'};
    CHECK(theme_logic_fit_name("abc", one, 1, 7)); /* no room: cut, empty */
    CHECK_EQ(one[0], 0);
    CHECK(!theme_logic_fit_name("abc", one, 0, 7)); /* out_size 0: untouched */
}

static void test_fit_name_never_overflows(void) {
    /* every length 0..20 for several out sizes: result always NUL-terminated within bounds */
    char in[32];
    for(size_t len = 0; len <= 20; len++) {
        memset(in, 'a', len);
        in[len] = '\0';
        for(size_t sz = 1; sz <= 12; sz++) {
            char out[16];
            memset(out, 0x7F, sizeof(out));
            theme_logic_fit_name(in, out, sz, 7);
            CHECK(strlen(out) <= sz - 1);
            CHECK(strlen(out) <= 7);
            CHECK_EQ(out[sz], 0x7F); /* nothing written past out_size */
        }
    }
}

/* ---- the shipped test packs: count the values after "Boot:" like FlipperFormat does ---- */
static long count_values(const char* path, const char* key) {
    FILE* f = fopen(path, "r");
    if(!f) return -1;
    char* line = malloc(8192);
    long result = -1;
    size_t klen = strlen(key);
    while(fgets(line, 8192, f)) {
        if(!strncmp(line, key, klen) && line[klen] == ':') {
            long n = 0;
            char* p = line + klen + 1;
            while(*p) {
                while(*p == ' ' || *p == '\t')
                    p++;
                if(*p == '\n' || *p == '\r' || !*p) break;
                n++;
                while(*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r')
                    p++;
            }
            result = n;
            break;
        }
    }
    free(line);
    fclose(f);
    return result;
}

static void test_clamp_packs(void) {
    const char* keys[] = {"Boot", "Launch", "Exit"};
    for(size_t i = 0; i < 3; i++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/zz_clamp48/sounds.txt", TEST_PACKS_DIR);
        long n48 = count_values(path, keys[i]);
        snprintf(path, sizeof(path), "%s/zz_clamp60/sounds.txt", TEST_PACKS_DIR);
        long n60 = count_values(path, keys[i]);
        CHECK_EQ(n48, 96); /* 48 notes */
        CHECK_EQ(n60, 120); /* 60 notes */
        CHECK(theme_logic_sound_count_usable((uint32_t)n48));
        CHECK(theme_logic_sound_count_usable((uint32_t)n60));
        CHECK_EQ(theme_logic_sound_clamp_count((uint32_t)n48, SOUND_THEME_NOTES_MAX), 96);
        CHECK_EQ(theme_logic_sound_clamp_count((uint32_t)n60, SOUND_THEME_NOTES_MAX), 96);
    }
}

int main(void) {
    RUN(test_clamp_count_math);
    RUN(test_sound_count_usable);
    RUN(test_fit_name);
    RUN(test_fit_name_never_overflows);
    RUN(test_clamp_packs);
    HOST_TEST_DONE();
}
