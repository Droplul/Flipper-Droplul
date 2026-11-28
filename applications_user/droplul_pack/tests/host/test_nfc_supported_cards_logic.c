#include "host_test.h"
#include "nfc_supported_cards_logic.h"

static void test_floor_value(void) {
    /* image (<= ~3 KB) + sync poller (~5.7 KB) must fit with room to spare */
    CHECK(NFC_SUPPORTED_CARDS_MIN_FREE_HEAP == 16 * 1024);
    CHECK(NFC_SUPPORTED_CARDS_MIN_FREE_HEAP >= 3 * 1024 + 6 * 1024 + 4 * 1024);
}

static void test_heap_ok(void) {
    CHECK(nfc_supported_cards_heap_ok(NFC_SUPPORTED_CARDS_MIN_FREE_HEAP));
    CHECK(nfc_supported_cards_heap_ok(28 * 1024)); /* NFC menu on a fresh boot */
    CHECK(nfc_supported_cards_heap_ok(100 * 1024));
}

static void test_heap_low_skips(void) {
    CHECK(!nfc_supported_cards_heap_ok(NFC_SUPPORTED_CARDS_MIN_FREE_HEAP - 1));
    CHECK(!nfc_supported_cards_heap_ok(15704)); /* hardware, -p4, NFC Read of MFC 1K */
    CHECK(!nfc_supported_cards_heap_ok(7824)); /* hardware low point that ran out of memory */
    CHECK(!nfc_supported_cards_heap_ok(0));
}

int main(void) {
    RUN(test_floor_value);
    RUN(test_heap_ok);
    RUN(test_heap_low_skips);
    HOST_TEST_DONE();
}
