#!/bin/sh
# Build and run the host tests for the theme / sound-theme / animation-list code.
# Compiles the exact firmware headers (theme_logic.h, animation_manifest.h) with the
# host compiler and ASan/UBSan. Usage: applications_user/droplul_pack/tests/host/run.sh
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../../.." && pwd)
PACK="$HERE/../.."
OUT=${TMPDIR:-/tmp}/droplul-host-tests
mkdir -p "$OUT"
CC=${CC:-cc}
CFLAGS="-std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined"
CFLAGS="$CFLAGS -I$HERE -I$REPO/applications/services/theme -I$REPO/applications/services/desktop/animations -I$REPO/applications/main/archive/helpers -I$REPO/applications/main/nfc/helpers"
CFLAGS="$CFLAGS -DTEST_PACKS_DIR=\"$PACK/test_packs\" -DMANIFEST_DIR=\"$PACK/dolphin-manifests\""
status=0
for t in test_theme_logic test_animation_manifest test_archive_search_logic test_nfc_supported_cards_logic; do
    echo "== $t"
    $CC $CFLAGS "$HERE/$t.c" -o "$OUT/$t"
    "$OUT/$t" || status=1
done
exit $status
