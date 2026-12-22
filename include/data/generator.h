#ifndef SMARTPORTFOLIO_DATA_GENERATOR_H
#define SMARTPORTFOLIO_DATA_GENERATOR_H

#include "core/status.h"
#include "models/asset.h"
#include "models/price_data.h"
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t   count;
    uint64_t seed;
    double   min_price;
    double   max_price;
    double   min_risk;
    double   max_risk;
    double   min_return_rate;  /* e.g., 0.03 => 3% of price */
    double   max_return_rate;  /* e.g., 0.35 => 35% of price */
} AssetGenConfig;

typedef struct {
    size_t   days;
    uint64_t seed;
    double   start_price;
    double   volatility;       /* Daily std/range factor, e.g., 0.04 */
    double   drift;            /* Daily trend factor, e.g., 0.001 */
    char     symbol[16];
} PriceGenConfig;

AssetGenConfig sp_default_asset_gen_config(size_t count, uint64_t seed);
PriceGenConfig sp_default_price_gen_config(size_t days, uint64_t seed);

SpStatus sp_generate_assets(const AssetGenConfig *cfg, AssetList *out_list);
SpStatus sp_generate_price_series(const PriceGenConfig *cfg, PriceSeries *out_series);

#endif /* SMARTPORTFOLIO_DATA_GENERATOR_H */
