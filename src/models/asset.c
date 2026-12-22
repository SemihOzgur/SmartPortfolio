#include "models/asset.h"
#include <stdlib.h>
#include <string.h>

void sp_asset_list_init(AssetList *list) {
    if (!list) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

bool sp_asset_list_reserve(AssetList *list, size_t capacity) {
    if (!list) {
        return false;
    }
    if (capacity <= list->capacity) {
        return true;
    }
    Asset *grown = (Asset *)realloc(list->items, capacity * sizeof(Asset));
    if (!grown) {
        return false;
    }
    list->items = grown;
    list->capacity = capacity;
    return true;
}

bool sp_asset_list_push(AssetList *list, const Asset *asset) {
    if (!list || !asset) {
        return false;
    }
    if (list->count >= list->capacity) {
        size_t next_cap = (list->capacity == 0) ? 16 : list->capacity * 2;
        if (!sp_asset_list_reserve(list, next_cap)) {
            return false;
        }
    }
    list->items[list->count++] = *asset;
    return true;
}

bool sp_asset_list_clone(const AssetList *src, AssetList *dst) {
    if (!src || !dst) {
        return false;
    }
    sp_asset_list_init(dst);
    if (src->count == 0) {
        return true;
    }
    if (!sp_asset_list_reserve(dst, src->count)) {
        return false;
    }
    memcpy(dst->items, src->items, src->count * sizeof(Asset));
    dst->count = src->count;
    return true;
}

void sp_asset_list_clear(AssetList *list) {
    if (!list) {
        return;
    }
    list->count = 0;
}

void sp_asset_list_free(AssetList *list) {
    if (!list) {
        return;
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}
