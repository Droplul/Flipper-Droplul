#include "host_test.h"
#include "archive_search_logic.h"

static void test_cap(void) {
    CHECK(archive_search_logic_verdict(0, 100000) == ArchiveSearchVerdictAdd);
    CHECK(archive_search_logic_verdict(ARCHIVE_SEARCH_MAX_RESULTS - 1, 100000) == ArchiveSearchVerdictAdd);
    CHECK(archive_search_logic_verdict(ARCHIVE_SEARCH_MAX_RESULTS, 100000) == ArchiveSearchVerdictTooMany);
    CHECK(archive_search_logic_verdict(100000, 100000) == ArchiveSearchVerdictTooMany);
    CHECK(ARCHIVE_SEARCH_MAX_RESULTS >= 100 && ARCHIVE_SEARCH_MAX_RESULTS <= 150);
}

static void test_heap_floor(void) {
    CHECK(ARCHIVE_SEARCH_MIN_FREE_HEAP == 48 * 1024);
    CHECK(archive_search_logic_verdict(0, ARCHIVE_SEARCH_MIN_FREE_HEAP) == ArchiveSearchVerdictAdd);
    CHECK(archive_search_logic_verdict(0, ARCHIVE_SEARCH_MIN_FREE_HEAP - 1) == ArchiveSearchVerdictLowMemory);
    CHECK(archive_search_logic_verdict(0, 0) == ArchiveSearchVerdictLowMemory);
    /* the cap wins when both apply: the user is told to refine either way */
    CHECK(archive_search_logic_verdict(ARCHIVE_SEARCH_MAX_RESULTS, 0) == ArchiveSearchVerdictTooMany);
}

static void test_excluded(void) {
    CHECK(archive_search_logic_is_excluded("/ext/dolphin"));
    CHECK(archive_search_logic_is_excluded("/ext/dolphin/L1_Waves_128x50/frame_0.bm"));
    CHECK(archive_search_logic_is_excluded("/ext/dolphin_themes"));
    CHECK(archive_search_logic_is_excluded("/ext/dolphin_themes/x/icons/nfc_0.bm"));
    CHECK(!archive_search_logic_is_excluded("/ext/dolphin_other"));
    CHECK(!archive_search_logic_is_excluded("/ext/dolphins/a.txt"));
    CHECK(!archive_search_logic_is_excluded("/ext/nfc/dolphin.nfc"));
    CHECK(!archive_search_logic_is_excluded("/ext"));
    CHECK(!archive_search_logic_is_excluded("/ext/subghz/dolphin"));
    CHECK(!archive_search_logic_is_excluded(""));
}

int main(void) {
    RUN(test_cap);
    RUN(test_heap_floor);
    RUN(test_excluded);
    HOST_TEST_DONE();
}
