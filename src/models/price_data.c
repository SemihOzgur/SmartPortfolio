#include "models/price_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sp_price_series_init(PriceSeries *series, const char *symbol) {
    if (!series) {
        return;
    }
    memset(series, 0, sizeof(*series));
    if (symbol) {
        snprintf(series->symbol, sizeof(series->symbol), "%s", symbol);
    }
}

bool sp_price_series_reserve(PriceSeries *series, size_t capacity) {
    if (!series) {
        return false;
    }
    if (capacity <= series->capacity) {
        return true;
    }
    PricePoint *grown = (PricePoint *)realloc(series->points, capacity * sizeof(PricePoint));
    if (!grown) {
        return false;
    }
    series->points = grown;
    series->capacity = capacity;
    return true;
}

bool sp_price_series_push(PriceSeries *series, const char *date, double price) {
    if (!series) {
        return false;
    }
    if (series->count >= series->capacity) {
        size_t next_cap = (series->capacity == 0) ? 32 : series->capacity * 2;
        if (!sp_price_series_reserve(series, next_cap)) {
            return false;
        }
    }
    PricePoint *pt = &series->points[series->count++];
    if (date) {
        snprintf(pt->date, sizeof(pt->date), "%s", date);
    } else {
        pt->date[0] = '\0';
    }
    pt->price = price;
    return true;
}

bool sp_price_series_clone(const PriceSeries *src, PriceSeries *dst) {
    if (!src || !dst) {
        return false;
    }
    sp_price_series_init(dst, src->symbol);
    if (src->count == 0) {
        return true;
    }
    if (!sp_price_series_reserve(dst, src->count)) {
        return false;
    }
    memcpy(dst->points, src->points, src->count * sizeof(PricePoint));
    dst->count = src->count;
    return true;
}

void sp_price_series_free(PriceSeries *series) {
    if (!series) {
        return;
    }
    free(series->points);
    memset(series, 0, sizeof(*series));
}

bool sp_price_series_compute_diffs(const PriceSeries *series, double **out_diffs, size_t *out_len) {
    if (!series || !out_diffs || !out_len || series->count < 2) {
        return false;
    }
    size_t len = series->count - 1;
    double *diffs = (double *)malloc(len * sizeof(double));
    if (!diffs) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        diffs[i] = series->points[i + 1].price - series->points[i].price;
    }
    *out_diffs = diffs;
    *out_len = len;
    return true;
}
