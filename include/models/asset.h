#ifndef SMARTPORTFOLIO_MODELS_ASSET_H
#define SMARTPORTFOLIO_MODELS_ASSET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t id;
    char     symbol[16];
    char     name[64];
    double   price;            /* Unit buy price (TL) */
    double   expected_return;  /* Expected unit profit (TL) */
    double   risk_score;       /* Risk score in (0, 100] */
    double   volume;           /* Trading volume */
    uint32_t max_quantity;     /* Max purchasable units (>= 1) */
} Asset;

typedef struct {
    Asset  *items;
    size_t  count;
    size_t  capacity;
} AssetList;

void sp_asset_list_init(AssetList *list);
bool sp_asset_list_reserve(AssetList *list, size_t capacity);
bool sp_asset_list_push(AssetList *list, const Asset *asset);
bool sp_asset_list_clone(const AssetList *src, AssetList *dst);
void sp_asset_list_clear(AssetList *list);
void sp_asset_list_free(AssetList *list);

#endif /* SMARTPORTFOLIO_MODELS_ASSET_H */
