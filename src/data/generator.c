#include "data/generator.h"
#include "data/prng.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kBaseTickers[] = {
    "THYAO", "ASELS", "GARAN", "AKBNK", "KCHOL", "TUPRS", "BIMAS", "SISE",
    "EREGL", "SAHOL", "FROTO", "TOASO", "PGSUS", "TCELL", "TTKOM", "YKBNK",
    "ISCTR", "HEKTS", "SASA",  "KOZAL", "ENKAI", "MGROS", "ARCLK", "PETKM",
    "BTC",   "ETH",   "SOL",   "AVAX",  "GLDTR", "USDTR"
};

static const char *kBaseNames[] = {
    "Turk Hava Yollari", "Aselsan Elektronik", "Garanti BBVA", "Akbank",
    "Koc Holding", "Tupras Rafineri", "BIM Magazalar", "Sisecam",
    "Erdemir Celik", "Sabanci Holding", "Ford Otosan", "Tofas Oto",
    "Pegasus Hava", "Turkcell", "Turk Telekom", "Yapi Kredi",
    "Is Bankasi C", "Hektas Ticaret", "Sasa Polyester", "Koza Altin",
    "Enka Insaat", "Migros Ticaret", "Arcelik", "Petkim",
    "Bitcoin Spot", "Ethereum Spot", "Solana Spot", "Avalanche Spot",
    "Altin ETF", "Doviz Sepet ETF"
};

static const char *kSectorPrefix[] = {
    "BIST", "FIN", "TECH", "ENRG", "IND", "CONS", "HLTH", "CRYP"
};

AssetGenConfig sp_default_asset_gen_config(size_t count, uint64_t seed) {
    AssetGenConfig cfg;
    cfg.count = count;
    cfg.seed = seed;
    cfg.min_price = 1200.0;
    cfg.max_price = 32000.0;
    cfg.min_risk = 8.0;
    cfg.max_risk = 92.0;
    cfg.min_return_rate = 0.04;
    cfg.max_return_rate = 0.34;
    return cfg;
}

PriceGenConfig sp_default_price_gen_config(size_t days, uint64_t seed) {
    PriceGenConfig cfg;
    cfg.days = days;
    cfg.seed = seed;
    cfg.start_price = 100.0;
    cfg.volatility = 0.045;
    cfg.drift = 0.0012;
    snprintf(cfg.symbol, sizeof(cfg.symbol), "THYAO");
    return cfg;
}

SpStatus sp_generate_assets(const AssetGenConfig *cfg, AssetList *out_list) {
    if (!cfg || !out_list || cfg->count == 0) {
        return SP_ERR_INVALID_ARG;
    }
    sp_asset_list_free(out_list);
    sp_asset_list_init(out_list);
    if (!sp_asset_list_reserve(out_list, cfg->count)) {
        return SP_ERR_NO_MEMORY;
    }

    SpRng rng;
    sp_rng_seed(&rng, cfg->seed);
    const size_t base_n = sizeof(kBaseTickers) / sizeof(kBaseTickers[0]);

    for (size_t i = 0; i < cfg->count; ++i) {
        Asset a;
        memset(&a, 0, sizeof(a));
        a.id = (uint32_t)(i + 1);

        if (i < base_n) {
            snprintf(a.symbol, sizeof(a.symbol), "%s", kBaseTickers[i]);
            snprintf(a.name, sizeof(a.name), "%s", kBaseNames[i]);
        } else {
            const char *pref = kSectorPrefix[i % (sizeof(kSectorPrefix) / sizeof(kSectorPrefix[0]))];
            snprintf(a.symbol, sizeof(a.symbol), "%s%04zu", pref, i + 1);
            snprintf(a.name, sizeof(a.name), "%s Varlik #%zu", pref, i + 1);
        }

        double price = sp_rng_range_double(&rng, cfg->min_price, cfg->max_price);
        /* Round to clean 10 TL increments for realistic financial presentation */
        a.price = round(price / 10.0) * 10.0;
        if (a.price < 10.0) {
            a.price = 10.0;
        }

        double risk = sp_rng_range_double(&rng, cfg->min_risk, cfg->max_risk);
        a.risk_score = round(risk * 10.0) / 10.0;

        /* Correlate return partially with risk + idiosyncratic alpha so Greedy != DP often */
        double risk_norm = (a.risk_score - cfg->min_risk) /
                           ((cfg->max_risk > cfg->min_risk) ? (cfg->max_risk - cfg->min_risk) : 1.0);
        double base_rate = cfg->min_return_rate +
                           risk_norm * (cfg->max_return_rate - cfg->min_return_rate) * 0.55;
        double alpha = sp_rng_range_double(&rng, -0.04, 0.14);
        double eff_rate = base_rate + alpha;
        if (eff_rate < 0.01) {
            eff_rate = 0.01;
        }
        a.expected_return = round((a.price * eff_rate) * 10.0) / 10.0;

        /* Log-like volume spread from 50K to 50M */
        double log_vol = sp_rng_range_double(&rng, 4.7, 7.7);
        a.volume = round(pow(10.0, log_vol));

        a.max_quantity = (uint32_t)sp_rng_range_u64(&rng, 1, 5);

        if (!sp_asset_list_push(out_list, &a)) {
            sp_asset_list_free(out_list);
            return SP_ERR_NO_MEMORY;
        }
    }
    return SP_OK;
}

SpStatus sp_generate_price_series(const PriceGenConfig *cfg, PriceSeries *out_series) {
    if (!cfg || !out_series || cfg->days < 2) {
        return SP_ERR_INVALID_ARG;
    }
    sp_price_series_free(out_series);
    sp_price_series_init(out_series, cfg->symbol[0] ? cfg->symbol : "SYNTH");
    if (!sp_price_series_reserve(out_series, cfg->days)) {
        return SP_ERR_NO_MEMORY;
    }

    SpRng rng;
    sp_rng_seed(&rng, cfg->seed);

    double price = (cfg->start_price > 1.0) ? cfg->start_price : 100.0;
    int year = 2024;
    int month = 1;
    int day = 1;
    static const int kMonthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    for (size_t i = 0; i < cfg->days; ++i) {
        char date_buf[16];
        snprintf(date_buf, sizeof(date_buf), "%04d-%02d-%02d", year, month, day);
        if (!sp_price_series_push(out_series, date_buf, round(price * 100.0) / 100.0)) {
            sp_price_series_free(out_series);
            return SP_ERR_NO_MEMORY;
        }

        /* Regime-switching random walk with gentle mean-reversion so 50k-day series stay realistic */
        double u1 = sp_rng_next_double(&rng) - 0.5;
        double u2 = sp_rng_next_double(&rng) - 0.5;
        double shock = (u1 + u2) * cfg->volatility;
        double wave = 0.006 * sin((double)i * 0.14);
        double anchor = (cfg->start_price > 1.0) ? cfg->start_price : 100.0;
        double mean_rev = 0.0015 * ((anchor * 2.5 - price) / (anchor * 2.5));
        double pct_change = cfg->drift * 0.25 + mean_rev + wave + shock;
        price = price * (1.0 + pct_change);
        if (price < 5.0) {
            price = 5.0;
        } else if (price > anchor * 100.0) {
            price = anchor * 100.0;
        }

        day++;
        int max_d = kMonthDays[month - 1];
        if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
            max_d = 29;
        }
        if (day > max_d) {
            day = 1;
            month++;
            if (month > 12) {
                month = 1;
                year++;
            }
        }
    }
    return SP_OK;
}
