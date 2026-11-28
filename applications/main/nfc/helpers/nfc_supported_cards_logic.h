#pragma once
/**
 * Heap floor for the supported-card plugins (header-only, no firmware dependencies, host-tested).
 *
 * Loading a parser .fal maps its sections into the heap (up to a few KB), and most MIFARE Classic
 * parsers then run a sync poller in verify()/read() that needs another ~6 KB (mf_classic_poller
 * 4.1 KB + two bit buffers). On a MIFARE Classic 1K the NFC app has little heap left at that
 * moment, and a failed malloc is a crash ("out of memory"). A parser that cannot be loaded safely
 * is skipped instead: the card is then shown as the plain MIFARE Classic card it is.
 */
#include <stdbool.h>
#include <stddef.h>

/** Free heap needed before a plugin is loaded: image + sync poller (~10 KB worst case) + reserve */
#define NFC_SUPPORTED_CARDS_MIN_FREE_HEAP (16U * 1024U)

static inline bool nfc_supported_cards_heap_ok(size_t free_heap) {
    return free_heap >= NFC_SUPPORTED_CARDS_MIN_FREE_HEAP;
}
