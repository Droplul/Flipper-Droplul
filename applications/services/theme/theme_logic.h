#pragma once
/**
 * Pure helpers of the theme / sound-theme code (no Furi, no storage), header-only
 * so firmware and host tests (applications_user/droplul_pack/tests/host) share
 * the exact same code.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/** Longest theme display name shown in Settings -> Theme without touching the < > arrows. */
#define THEME_DISPLAY_NAME_MAX 7

/** A sounds.txt key is usable when it holds at least one <hz> <ms> pair. */
static inline bool theme_logic_sound_count_usable(uint32_t value_count) {
    return value_count >= 2;
}

/**
 * Number of uint32 values to read for a sound key: whole <hz> <ms> pairs only
 * (an odd trailing value is dropped), at most `max_notes` pairs (the clamp).
 */
static inline uint32_t theme_logic_sound_clamp_count(uint32_t value_count, uint32_t max_notes) {
    uint32_t count = value_count & ~1UL;
    if(count > max_notes * 2) count = max_notes * 2;
    return count;
}

/**
 * Copy `name` into `out` for display: at most `max_chars` characters (UTF-8
 * sequences are never cut in half) and at most `out_size - 1` bytes; trailing
 * spaces are removed. Always NUL terminates.
 *
 * @return true when the name had to be shortened
 */
static inline bool
    theme_logic_fit_name(const char* name, char* out, size_t out_size, size_t max_chars) {
    if(out_size == 0) return false;
    size_t chars = 0;
    size_t len = 0;
    size_t i = 0;
    bool cut = false;
    while(name[i]) {
        size_t seq = 1;
        unsigned char c = (unsigned char)name[i];
        if(c >= 0xF0) {
            seq = 4;
        } else if(c >= 0xE0) {
            seq = 3;
        } else if(c >= 0xC0) {
            seq = 2;
        }
        /* a broken sequence (NUL or end inside it) is treated as single bytes */
        for(size_t k = 1; k < seq; k++) {
            if(((unsigned char)name[i + k] & 0xC0) != 0x80) {
                seq = 1;
                break;
            }
        }
        if(chars >= max_chars || len + seq > out_size - 1) {
            cut = true;
            break;
        }
        for(size_t k = 0; k < seq; k++) {
            out[len++] = name[i + k];
        }
        i += seq;
        chars++;
    }
    while(len > 0 && out[len - 1] == ' ')
        len--;
    out[len] = '\0';
    return cut;
}
