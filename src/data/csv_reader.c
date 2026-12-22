#include "data/csv_reader.h"
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *trim_whitespace(char *s) {
    while (*s && isspace((unsigned char)*s)) {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    return s;
}

static bool parse_double_strict(const char *s, double *out) {
    if (!s || !*s) {
        return false;
    }
    char *end = NULL;
    double val = strtod(s, &end);
    if (end == s || !isfinite(val)) {
        return false;
    }
    while (*end && isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return false;
    }
    *out = val;
    return true;
}

static int split_csv_line(char *line, char **cols, int max_cols) {
    int count = 0;
    char *p = line;
    while (*p && count < max_cols) {
        char *start = p;
        if (*p == '"') {
            start = ++p;
            while (*p && *p != '"') {
                p++;
            }
            if (*p == '"') {
                *p++ = '\0';
            }
            if (*p == ',') {
                p++;
            }
        } else {
            while (*p && *p != ',' && *p != '\r' && *p != '\n') {
                p++;
            }
            if (*p == ',') {
                *p++ = '\0';
            } else {
                *p = '\0';
            }
        }
        cols[count++] = trim_whitespace(start);
    }
    return count;
}

static int ci_strcmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a++);
        int cb = tolower((unsigned char)*b++);
        if (ca != cb) {
            return ca - cb;
        }
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

SpStatus sp_csv_load_assets(const char *filepath,
                            AssetList *out_assets,
                            CsvImportReport *out_report) {
    if (!filepath || !out_assets) {
        return SP_ERR_INVALID_ARG;
    }
    if (out_report) {
        memset(out_report, 0, sizeof(*out_report));
    }

    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        if (out_report) {
            snprintf(out_report->last_error, sizeof(out_report->last_error),
                     "Dosya acilamadi: %s", filepath);
        }
        return SP_ERR_IO;
    }

    char line[1024];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        if (out_report) {
            snprintf(out_report->last_error, sizeof(out_report->last_error),
                     "CSV dosyasi bos.");
        }
        return SP_ERR_EMPTY;
    }

    /* Strip UTF-8 BOM if present */
    char *hdr_line = line;
    if ((unsigned char)hdr_line[0] == 0xEF &&
        (unsigned char)hdr_line[1] == 0xBB &&
        (unsigned char)hdr_line[2] == 0xBF) {
        hdr_line += 3;
    }

    char *hdr_cols[16];
    int n_hdr = split_csv_line(hdr_line, hdr_cols, 16);

    int idx_symbol = -1, idx_name = -1, idx_price = -1;
    int idx_return = -1, idx_risk = -1, idx_volume = -1, idx_maxqty = -1;

    for (int i = 0; i < n_hdr; ++i) {
        if (ci_strcmp(hdr_cols[i], "symbol") == 0) idx_symbol = i;
        else if (ci_strcmp(hdr_cols[i], "name") == 0) idx_name = i;
        else if (ci_strcmp(hdr_cols[i], "price") == 0) idx_price = i;
        else if (ci_strcmp(hdr_cols[i], "expected_return") == 0) idx_return = i;
        else if (ci_strcmp(hdr_cols[i], "risk") == 0 || ci_strcmp(hdr_cols[i], "risk_score") == 0) idx_risk = i;
        else if (ci_strcmp(hdr_cols[i], "volume") == 0) idx_volume = i;
        else if (ci_strcmp(hdr_cols[i], "max_quantity") == 0) idx_maxqty = i;
    }

    if (idx_symbol < 0 || idx_price < 0 || idx_return < 0 || idx_risk < 0) {
        fclose(fp);
        if (out_report) {
            snprintf(out_report->last_error, sizeof(out_report->last_error),
                     "Zorunlu basliklar eksik (symbol, price, expected_return, risk).");
        }
        return SP_ERR_PARSE;
    }

    AssetList loaded;
    sp_asset_list_init(&loaded);
    size_t row_num = 1;

    while (fgets(line, sizeof(line), fp)) {
        row_num++;
        char *trimmed = trim_whitespace(line);
        if (*trimmed == '\0') {
            continue;
        }
        char *cols[16];
        int n_cols = split_csv_line(trimmed, cols, 16);
        int needed = idx_symbol;
        if (idx_price > needed) needed = idx_price;
        if (idx_return > needed) needed = idx_return;
        if (idx_risk > needed) needed = idx_risk;

        if (n_cols <= needed) {
            if (out_report) {
                out_report->rows_skipped++;
                snprintf(out_report->last_error, sizeof(out_report->last_error),
                         "Satir %zu: eksik sutun.", row_num);
            }
            continue;
        }

        double price = 0.0, exp_ret = 0.0, risk = 0.0, volume = 100000.0;
        double max_qty_d = 1.0;

        bool ok = (cols[idx_symbol][0] != '\0') &&
                  parse_double_strict(cols[idx_price], &price) &&
                  parse_double_strict(cols[idx_return], &exp_ret) &&
                  parse_double_strict(cols[idx_risk], &risk) &&
                  price > 0.0 && exp_ret >= 0.0 && risk > 0.0;

        if (ok && idx_volume >= 0 && idx_volume < n_cols && cols[idx_volume][0] != '\0') {
            if (!parse_double_strict(cols[idx_volume], &volume) || volume < 0.0) {
                ok = false;
            }
        }
        if (ok && idx_maxqty >= 0 && idx_maxqty < n_cols && cols[idx_maxqty][0] != '\0') {
            if (!parse_double_strict(cols[idx_maxqty], &max_qty_d) || max_qty_d < 1.0) {
                ok = false;
            }
        }

        if (!ok) {
            if (out_report) {
                out_report->rows_skipped++;
                snprintf(out_report->last_error, sizeof(out_report->last_error),
                         "Satir %zu: gecersiz sayisal/negatif deger.", row_num);
            }
            continue;
        }

        Asset a;
        memset(&a, 0, sizeof(a));
        a.id = (uint32_t)(loaded.count + 1);
        snprintf(a.symbol, sizeof(a.symbol), "%s", cols[idx_symbol]);
        if (idx_name >= 0 && idx_name < n_cols && cols[idx_name][0] != '\0') {
            snprintf(a.name, sizeof(a.name), "%s", cols[idx_name]);
        } else {
            snprintf(a.name, sizeof(a.name), "%s Asset", cols[idx_symbol]);
        }
        a.price = price;
        a.expected_return = exp_ret;
        a.risk_score = risk;
        a.volume = volume;
        a.max_quantity = (uint32_t)max_qty_d;

        if (!sp_asset_list_push(&loaded, &a)) {
            sp_asset_list_free(&loaded);
            fclose(fp);
            return SP_ERR_NO_MEMORY;
        }
        if (out_report) {
            out_report->rows_read++;
        }
    }

    fclose(fp);
    if (loaded.count == 0) {
        sp_asset_list_free(&loaded);
        return SP_ERR_EMPTY;
    }

    sp_asset_list_free(out_assets);
    *out_assets = loaded;
    return SP_OK;
}

SpStatus sp_csv_load_price_series(const char *filepath,
                                  const char *symbol_filter,
                                  PriceSeries *out_series,
                                  CsvImportReport *out_report) {
    if (!filepath || !out_series) {
        return SP_ERR_INVALID_ARG;
    }
    if (out_report) {
        memset(out_report, 0, sizeof(*out_report));
    }

    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        if (out_report) {
            snprintf(out_report->last_error, sizeof(out_report->last_error),
                     "Dosya acilamadi: %s", filepath);
        }
        return SP_ERR_IO;
    }

    char line[1024];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return SP_ERR_EMPTY;
    }

    char *hdr_line = line;
    if ((unsigned char)hdr_line[0] == 0xEF &&
        (unsigned char)hdr_line[1] == 0xBB &&
        (unsigned char)hdr_line[2] == 0xBF) {
        hdr_line += 3;
    }

    char *hdr_cols[16];
    int n_hdr = split_csv_line(hdr_line, hdr_cols, 16);

    int idx_date = -1, idx_price = -1, idx_symbol = -1;
    for (int i = 0; i < n_hdr; ++i) {
        if (ci_strcmp(hdr_cols[i], "date") == 0) idx_date = i;
        else if (ci_strcmp(hdr_cols[i], "price") == 0 || ci_strcmp(hdr_cols[i], "close") == 0) idx_price = i;
        else if (ci_strcmp(hdr_cols[i], "symbol") == 0) idx_symbol = i;
    }

    if (idx_date < 0 || idx_price < 0) {
        fclose(fp);
        if (out_report) {
            snprintf(out_report->last_error, sizeof(out_report->last_error),
                     "Fiyat serisi icin date ve price sutunlari gereklidir.");
        }
        return SP_ERR_PARSE;
    }

    PriceSeries loaded;
    sp_price_series_init(&loaded, (symbol_filter && *symbol_filter) ? symbol_filter : "CSV");

    size_t row_num = 1;
    while (fgets(line, sizeof(line), fp)) {
        row_num++;
        char *trimmed = trim_whitespace(line);
        if (*trimmed == '\0') {
            continue;
        }
        char *cols[16];
        int n_cols = split_csv_line(trimmed, cols, 16);
        int needed = (idx_date > idx_price) ? idx_date : idx_price;
        if (n_cols <= needed) {
            if (out_report) out_report->rows_skipped++;
            continue;
        }
        if (symbol_filter && *symbol_filter && idx_symbol >= 0 && idx_symbol < n_cols) {
            if (ci_strcmp(cols[idx_symbol], symbol_filter) != 0) {
                continue;
            }
        } else if (loaded.count == 0 && idx_symbol >= 0 && idx_symbol < n_cols && cols[idx_symbol][0] != '\0') {
            snprintf(loaded.symbol, sizeof(loaded.symbol), "%s", cols[idx_symbol]);
        }

        double price = 0.0;
        if (cols[idx_date][0] == '\0' || !parse_double_strict(cols[idx_price], &price) || price <= 0.0) {
            if (out_report) {
                out_report->rows_skipped++;
                snprintf(out_report->last_error, sizeof(out_report->last_error),
                         "Satir %zu: gecersiz tarih veya fiyat.", row_num);
            }
            continue;
        }

        if (!sp_price_series_push(&loaded, cols[idx_date], price)) {
            sp_price_series_free(&loaded);
            fclose(fp);
            return SP_ERR_NO_MEMORY;
        }
        if (out_report) {
            out_report->rows_read++;
        }
    }

    fclose(fp);
    if (loaded.count < 2) {
        sp_price_series_free(&loaded);
        return SP_ERR_EMPTY;
    }

    sp_price_series_free(out_series);
    *out_series = loaded;
    return SP_OK;
}
