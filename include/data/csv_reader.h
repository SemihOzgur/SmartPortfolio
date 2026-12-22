#ifndef SMARTPORTFOLIO_DATA_CSV_READER_H
#define SMARTPORTFOLIO_DATA_CSV_READER_H

#include "core/status.h"
#include "models/asset.h"
#include "models/price_data.h"
#include <stddef.h>

typedef struct {
    size_t rows_read;
    size_t rows_skipped;
    char   last_error[256];
} CsvImportReport;

/*
 * Loads financial assets from CSV.
 * Supports header columns: symbol,price,expected_return,risk,volume,date (and optional name,max_quantity).
 * Validates numeric fields and rejects malformed/negative-price rows cleanly.
 */
SpStatus sp_csv_load_assets(const char *filepath,
                            AssetList *out_assets,
                            CsvImportReport *out_report);

/*
 * Loads historical price series (date, price, optional symbol) from CSV.
 * Works with both dedicated price CSVs and full asset CSVs containing date & price.
 */
SpStatus sp_csv_load_price_series(const char *filepath,
                                  const char *symbol_filter,
                                  PriceSeries *out_series,
                                  CsvImportReport *out_report);

#endif /* SMARTPORTFOLIO_DATA_CSV_READER_H */
