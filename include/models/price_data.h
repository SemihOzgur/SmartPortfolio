#ifndef SMARTPORTFOLIO_MODELS_PRICE_DATA_H
#define SMARTPORTFOLIO_MODELS_PRICE_DATA_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char   date[16]; /* YYYY-MM-DD */
    double price;
} PricePoint;

typedef struct {
    char        symbol[16];
    PricePoint *points;
    size_t      count;
    size_t      capacity;
} PriceSeries;

void sp_price_series_init(PriceSeries *series, const char *symbol);
bool sp_price_series_reserve(PriceSeries *series, size_t capacity);
bool sp_price_series_push(PriceSeries *series, const char *date, double price);
bool sp_price_series_clone(const PriceSeries *src, PriceSeries *dst);
void sp_price_series_free(PriceSeries *series);

/* Computes daily price differences d[k] = p[k+1] - p[k] of length count-1. */
bool sp_price_series_compute_diffs(const PriceSeries *series, double **out_diffs, size_t *out_len);

#endif /* SMARTPORTFOLIO_MODELS_PRICE_DATA_H */
