#include "namechanger.h"

#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_version.h>

/* Internal HAL helper; not a public SDK export. */
bool furi_hal_version_apply_display_name(const char* name);
#include <cli/cli_vcp.h>
#include <bt/bt_service/bt.h>
#include <storage/storage.h>
#include <flipper_format/flipper_format.h>

#define TAG "NameChanger"

static bool namechanger_is_valid_name(const char* name) {
    if(name == NULL) {
        return false;
    }
    size_t size = strlen(name);
    if(size == 0 || size > (size_t)FURI_HAL_VERSION_NAME_LENGTH) {
        return false;
    }
    for(; *name; ++name) {
        const char c = *name;
        if((c < '0' || c > '9') && (c < 'A' || c > 'Z') && (c < 'a' || c > 'z')) {
            return false;
        }
    }
    return true;
}

bool namechanger_load(char* out, size_t out_size) {
    furi_assert(out);
    furi_assert(out_size > 0);
    out[0] = '\0';

    Storage* storage = furi_record_open(RECORD_STORAGE);
    FuriString* str = furi_string_alloc();
    FlipperFormat* file = flipper_format_file_alloc(storage);
    bool res = false;

    do {
        uint32_t version;
        if(!flipper_format_file_open_existing(file, NAMECHANGER_PATH)) break;
        if(!flipper_format_read_header(file, str, &version)) break;
        if(furi_string_cmp_str(str, NAMECHANGER_HEADER)) break;
        if(version != NAMECHANGER_VERSION) break;
        if(!flipper_format_read_string(file, "Name", str)) break;
        if(!namechanger_is_valid_name(furi_string_get_cstr(str))) break;
        strlcpy(out, furi_string_get_cstr(str), out_size);
        res = true;
    } while(false);

    flipper_format_free(file);
    furi_string_free(str);
    furi_record_close(RECORD_STORAGE);
    return res;
}

bool namechanger_save(const char* name) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    bool res = false;

    if(name == NULL || name[0] == '\0') {
        res = storage_simply_remove(storage, NAMECHANGER_PATH);
    } else if(namechanger_is_valid_name(name)) {
        FlipperFormat* file = flipper_format_file_alloc(storage);
        do {
            if(!storage_simply_mkdir(storage, EXT_PATH("dolphin"))) break;
            if(!flipper_format_file_open_always(file, NAMECHANGER_PATH)) break;
            if(!flipper_format_write_header_cstr(file, NAMECHANGER_HEADER, NAMECHANGER_VERSION))
                break;
            if(!flipper_format_write_string_cstr(file, "Name", name)) break;
            res = true;
        } while(false);
        flipper_format_free(file);
    }

    furi_record_close(RECORD_STORAGE);
    return res;
}

int32_t namechanger_on_system_start(void* p) {
    UNUSED(p);
    if(furi_hal_rtc_get_boot_mode() != FuriHalRtcBootModeNormal) {
        return 0;
    }

    uint8_t timeout = 0;
    while(!furi_record_exists(RECORD_CLI_VCP) || !furi_record_exists(RECORD_BT) ||
          !furi_record_exists(RECORD_STORAGE)) {
        timeout++;
        if(timeout > 250) {
            return 0;
        }
        furi_delay_ms(5);
    }

    Storage* storage = furi_record_open(RECORD_STORAGE);
    timeout = 0;
    while(timeout < 11) {
        if(storage_sd_status(storage) == FSE_OK) break;
        furi_delay_ms(250);
        timeout++;
    }
    furi_record_close(RECORD_STORAGE);

    char name[FURI_HAL_VERSION_ARRAY_NAME_LENGTH] = {0};
    if(!namechanger_load(name, sizeof(name))) {
        return 0;
    }

    /* Display and Bluetooth advertised name only — MAC and serial stay factory. */
    furi_hal_version_apply_display_name(name);

    CliVcp* cli = furi_record_open(RECORD_CLI_VCP);
    cli_vcp_disable(cli);
    furi_delay_ms(2);
    cli_vcp_enable(cli);
    furi_record_close(RECORD_CLI_VCP);

    Bt* bt = furi_record_open(RECORD_BT);
    bt_profile_restore_default(bt);
    furi_record_close(RECORD_BT);

    FURI_LOG_I(TAG, "Applied display name");
    return 0;
}
