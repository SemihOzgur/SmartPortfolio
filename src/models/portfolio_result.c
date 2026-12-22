#include "models/portfolio_result.h"
#include "models/sort_result.h"
#include "models/asset.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

void sp_portfolio_result_init(PortfolioResult *res) {
    if (!res) {
        return;
    }
    memset(res, 0, sizeof(*res));
}

void sp_portfolio_result_free(PortfolioResult *res) {
    if (!res) {
        return;
    }
    free(res->selections);
    memset(res, 0, sizeof(*res));
}

void sp_portfolio_comparison_free(PortfolioComparison *cmp) {
    if (!cmp) {
        return;
    }
    sp_portfolio_result_free(&cmp->dp_01);
    sp_portfolio_result_free(&cmp->greedy_01);
    sp_portfolio_result_free(&cmp->fractional_cost);
    sp_portfolio_result_free(&cmp->fractional_risk);
    cmp->optimality_gap_pct = 0.0;
}

double sp_compute_optimality_gap(double dp_return, double greedy_01_return) {
    if (dp_return <= 1e-12) {
        return 0.0;
    }
    double diff = dp_return - greedy_01_return;
    if (diff < 0.0 && fabs(diff) < 1e-9) {
        diff = 0.0;
    }
    double gap = (diff / dp_return) * 100.0;
    return (gap < 0.0) ? 0.0 : gap;
}

const char *sp_sort_key_name(AssetSortKey key) {
    switch (key) {
        case SORT_KEY_VOLUME: return "Islem Hacmi";
        case SORT_KEY_RISK: return "Risk Skoru";
        case SORT_KEY_EXPECTED_RETURN: return "Beklenen Getiri";
        case SORT_KEY_PRICE: return "Varlik Fiyati";
        default: return "Bilinmeyen";
    }
}

double sp_asset_sort_value(const void *asset_ptr, AssetSortKey key) {
    const Asset *a = (const Asset *)asset_ptr;
    if (!a) {
        return 0.0;
    }
    switch (key) {
        case SORT_KEY_VOLUME: return a->volume;
        case SORT_KEY_RISK: return a->risk_score;
        case SORT_KEY_EXPECTED_RETURN: return a->expected_return;
        case SORT_KEY_PRICE: return a->price;
        default: return a->price;
    }
}
