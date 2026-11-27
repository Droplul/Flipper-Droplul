#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <storage/storage.h>

#define NAMECHANGER_HEADER  "Flipper Name File"
#define NAMECHANGER_VERSION 1
#define NAMECHANGER_PATH    EXT_PATH("dolphin/name.settings")

/** Load a previously saved display name. Returns false if none is set or invalid. */
bool namechanger_load(char* out, size_t out_size);

/** Save a display name, or delete the file when name is empty to restore the factory name. */
bool namechanger_save(const char* name);
