#include "ui/charts.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void fill_card_bg(cairo_t *cr, int w, int h) {
    cairo_set_source_rgb(cr, 0.082, 0.110, 0.161); /* #151C29 */
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
}

static void draw_centered_placeholder(cairo_t *cr, int w, int h, const char *msg) {
    fill_card_bg(cr, w, h);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 13.0);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_text_extents_t ext;
    cairo_text_extents(cr, msg, &ext);
    cairo_move_to(cr, (w - ext.width) / 2.0, (h + ext.height) / 2.0);
    cairo_show_text(cr, msg);
}

static const double kPalette[8][3] = {
    {0.231, 0.510, 0.965}, /* #3B82F6 Blue */
    {0.133, 0.773, 0.369}, /* #22C55E Green */
    {0.961, 0.620, 0.043}, /* #F59E0B Amber */
    {0.937, 0.267, 0.267}, /* #EF4444 Red */
    {0.659, 0.333, 0.969}, /* #A855F7 Purple */
    {0.024, 0.714, 0.831}, /* #06B6D4 Cyan */
    {0.925, 0.282, 0.600}, /* #EC4899 Pink */
    {0.518, 0.800, 0.086}  /* #84CC16 Lime */
};

void sp_chart_draw_portfolio_allocation(cairo_t *cr, int w, int h, const PortfolioResult *res) {
    if (!res || res->selection_count == 0) {
        draw_centered_placeholder(cr, w, h, "Portfoy dagilimi icin bir algoritma calistirin.");
        return;
    }

    fill_card_bg(cr, w, h);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_move_to(cr, 16, 24);
    cairo_show_text(cr, res->algorithm_name);

    size_t show = (res->selection_count > 10) ? 10 : res->selection_count;
    double pad_l = 86.0, pad_r = 120.0, pad_t = 42.0, pad_b = 28.0;
    double gw = (double)w - pad_l - pad_r;
    double gh = (double)h - pad_t - pad_b;
    if (gw < 40.0 || gh < 40.0) return;

    double max_alloc = 1.0;
    for (size_t i = 0; i < show; ++i) {
        if (res->selections[i].allocated_capital > max_alloc) {
            max_alloc = res->selections[i].allocated_capital;
        }
    }

    double row_h = gh / (double)show;
    double bar_h = row_h * 0.62;
    if (bar_h > 24.0) bar_h = 24.0;

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11.0);

    for (size_t i = 0; i < show; ++i) {
        const PortfolioSelection *s = &res->selections[i];
        double y = pad_t + (double)i * row_h + (row_h - bar_h) * 0.5;
        double bw = (s->allocated_capital / max_alloc) * gw;

        /* Symbol label */
        cairo_set_source_rgb(cr, 0.89, 0.91, 0.94);
        cairo_move_to(cr, 14, y + bar_h * 0.72);
        cairo_show_text(cr, s->symbol);

        /* Track */
        cairo_set_source_rgb(cr, 0.12, 0.16, 0.24);
        cairo_rectangle(cr, pad_l, y, gw, bar_h);
        cairo_fill(cr);

        /* Bar */
        const double *c = kPalette[i % 8];
        cairo_set_source_rgb(cr, c[0], c[1], c[2]);
        cairo_rectangle(cr, pad_l, y, bw, bar_h);
        cairo_fill(cr);

        /* Fraction badge / amount text */
        char info[64];
        if (s->fraction < 0.9999) {
            snprintf(info, sizeof(info), "%.0f TL (%%%.1f)", s->allocated_capital, s->fraction * 100.0);
        } else {
            snprintf(info, sizeof(info), "%.0f TL (+%.0f)", s->allocated_capital, s->expected_gain);
        }
        cairo_set_source_rgb(cr, 0.80, 0.85, 0.92);
        cairo_move_to(cr, pad_l + gw + 8, y + bar_h * 0.72);
        cairo_show_text(cr, info);
    }

    /* Budget utilization footer bar */
    double util = (res->total_budget > 0.0) ? (res->used_capital / res->total_budget) : 0.0;
    if (util > 1.0) util = 1.0;
    char foot[128];
    snprintf(foot, sizeof(foot), "Sermaye Kullanimi: %%%.1f | Kullanilan: %.0f TL | Kalan: %.0f TL",
             util * 100.0, res->used_capital, res->remaining_capital);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_set_font_size(cr, 10.5);
    cairo_move_to(cr, 14, (double)h - 8.0);
    cairo_show_text(cr, foot);
}

void sp_chart_draw_portfolio_comparison(cairo_t *cr, int w, int h, const PortfolioComparison *cmp) {
    if (!cmp || (cmp->dp_01.total_budget <= 0.0)) {
        draw_centered_placeholder(cr, w, h, "Karsilastirma grafigi icin 'Tumunu Karsilastir' butonuna basin.");
        return;
    }

    fill_card_bg(cr, w, h);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_move_to(cr, 16, 24);
    cairo_show_text(cr, "Algoritma / Toplam Beklenen Getiri (Ayni Veri Seti ve Butce)");

    const char *labels[4] = {
        "0/1 DP (Optimal)",
        "0/1 Greedy",
        "Fractional (G/M)",
        "Greedy (G/Risk)"
    };
    double vals[4] = {
        cmp->dp_01.total_expected_return,
        cmp->greedy_01.total_expected_return,
        cmp->fractional_cost.total_expected_return,
        cmp->fractional_risk.total_expected_return
    };
    double max_v = 1.0;
    for (int i = 0; i < 4; ++i) {
        if (vals[i] > max_v) max_v = vals[i];
    }

    double pad_l = 64.0, pad_r = 24.0, pad_t = 44.0, pad_b = 54.0;
    double gw = (double)w - pad_l - pad_r;
    double gh = (double)h - pad_t - pad_b;
    if (gw < 60.0 || gh < 40.0) return;

    /* Grid */
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10.0);
    for (int g = 0; g <= 4; ++g) {
        double frac = (double)g / 4.0;
        double py = pad_t + gh - frac * gh;
        cairo_set_source_rgba(cr, 0.30, 0.38, 0.50, 0.35);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, pad_l, py);
        cairo_line_to(cr, pad_l + gw, py);
        cairo_stroke(cr);

        char tbuf[32];
        snprintf(tbuf, sizeof(tbuf), "%.0f", max_v * frac);
        cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
        cairo_move_to(cr, 10, py + 4);
        cairo_show_text(cr, tbuf);
    }

    double slot = gw / 4.0;
    double bar_w = slot * 0.52;
    for (int i = 0; i < 4; ++i) {
        double bh = (vals[i] / max_v) * gh;
        double bx = pad_l + (double)i * slot + (slot - bar_w) * 0.5;
        double by = pad_t + gh - bh;

        const double *c = kPalette[i];
        cairo_set_source_rgb(cr, c[0], c[1], c[2]);
        cairo_rectangle(cr, bx, by, bar_w, bh);
        cairo_fill(cr);

        char vbuf[32];
        snprintf(vbuf, sizeof(vbuf), "%.0f TL", vals[i]);
        cairo_set_source_rgb(cr, 0.95, 0.97, 1.0);
        cairo_set_font_size(cr, 11.0);
        cairo_move_to(cr, bx, by - 6);
        cairo_show_text(cr, vbuf);

        cairo_set_source_rgb(cr, 0.75, 0.80, 0.88);
        cairo_set_font_size(cr, 10.5);
        cairo_move_to(cr, bx - 8, pad_t + gh + 18);
        cairo_show_text(cr, labels[i]);
    }

    char gap_txt[128];
    snprintf(gap_txt, sizeof(gap_txt),
             "0/1 Optimalite Acigi (DP vs 0/1 Greedy): %%%.2f  |  Not: Fractional farkli modeldir.",
             cmp->optimality_gap_pct);
    cairo_set_source_rgb(cr, 0.96, 0.75, 0.25);
    cairo_set_font_size(cr, 11.0);
    cairo_move_to(cr, 16, (double)h - 10);
    cairo_show_text(cr, gap_txt);
}

void sp_chart_draw_price_and_window(cairo_t *cr, int w, int h,
                                    const PriceSeries *series,
                                    const SubarrayResult *res,
                                    int highlight_step_day) {
    if (!series || series->count < 2) {
        draw_centered_placeholder(cr, w, h, "Fiyat serisi yukleyin veya sentetik seri olusturun.");
        return;
    }

    fill_card_bg(cr, w, h);

    double pad_l = 62.0, pad_r = 22.0, pad_t = 34.0, pad_b = 34.0;
    double gw = (double)w - pad_l - pad_r;
    double gh = (double)h - pad_t - pad_b;
    if (gw < 60.0 || gh < 50.0) return;

    double min_p = DBL_MAX, max_p = -DBL_MAX;
    for (size_t i = 0; i < series->count; ++i) {
        if (series->points[i].price < min_p) min_p = series->points[i].price;
        if (series->points[i].price > max_p) max_p = series->points[i].price;
    }
    double span = max_p - min_p;
    if (span < 1e-6) span = 1.0;
    min_p -= span * 0.08;
    max_p += span * 0.08;
    span = max_p - min_p;

    /* Title */
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.5);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    char ttl[128];
    snprintf(ttl, sizeof(ttl), "%s Tarihsel Fiyat Grafigi (%zu gun)", series->symbol, series->count);
    cairo_move_to(cr, 16, 22);
    cairo_show_text(cr, ttl);

    /* Horizontal Grid */
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10.0);
    for (int g = 0; g <= 4; ++g) {
        double frac = (double)g / 4.0;
        double py = pad_t + gh - frac * gh;
        cairo_set_source_rgba(cr, 0.30, 0.38, 0.50, 0.35);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, pad_l, py);
        cairo_line_to(cr, pad_l + gw, py);
        cairo_stroke(cr);

        char lbl[32];
        snprintf(lbl, sizeof(lbl), "%.1f", min_p + frac * span);
        cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
        cairo_move_to(cr, 10, py + 4);
        cairo_show_text(cr, lbl);
    }

    size_t n = series->count;
    /* Highlight Optimal Profit Window band */
    if (res && res->valid && res->sell_day < n && res->buy_day < res->sell_day) {
        double x1 = pad_l + ((double)res->buy_day / (double)(n - 1)) * gw;
        double x2 = pad_l + ((double)res->sell_day / (double)(n - 1)) * gw;
        if (res->gross_profit > 0.0) {
            cairo_set_source_rgba(cr, 0.133, 0.773, 0.369, 0.16);
        } else {
            cairo_set_source_rgba(cr, 0.937, 0.267, 0.267, 0.16);
        }
        cairo_rectangle(cr, x1, pad_t, x2 - x1, gh);
        cairo_fill(cr);
    }

    /* Active animation step vertical marker */
    if (highlight_step_day >= 0 && (size_t)highlight_step_day < n) {
        double sx = pad_l + ((double)highlight_step_day / (double)(n - 1)) * gw;
        cairo_set_source_rgba(cr, 0.961, 0.620, 0.043, 0.85);
        cairo_set_line_width(cr, 1.6);
        cairo_move_to(cr, sx, pad_t);
        cairo_line_to(cr, sx, pad_t + gh);
        cairo_stroke(cr);
    }

    /* Price Curve */
    cairo_set_source_rgb(cr, 0.231, 0.510, 0.965);
    cairo_set_line_width(cr, 2.0);
    for (size_t i = 0; i < n; ++i) {
        double px = pad_l + ((double)i / (double)(n - 1)) * gw;
        double py = pad_t + gh - ((series->points[i].price - min_p) / span) * gh;
        if (i == 0) cairo_move_to(cr, px, py);
        else cairo_line_to(cr, px, py);
    }
    cairo_stroke(cr);

    /* Buy & Sell markers */
    if (res && res->valid && res->sell_day < n) {
        double bx = pad_l + ((double)res->buy_day / (double)(n - 1)) * gw;
        double by = pad_t + gh - ((series->points[res->buy_day].price - min_p) / span) * gh;
        double sx = pad_l + ((double)res->sell_day / (double)(n - 1)) * gw;
        double sy = pad_t + gh - ((series->points[res->sell_day].price - min_p) / span) * gh;

        /* Buy circle (Green) */
        cairo_set_source_rgb(cr, 0.133, 0.773, 0.369);
        cairo_arc(cr, bx, by, 5.5, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_set_font_size(cr, 10.5);
        cairo_move_to(cr, bx - 16, by + 18);
        cairo_show_text(cr, "ALIS");

        /* Sell circle (Red) */
        cairo_set_source_rgb(cr, 0.937, 0.267, 0.267);
        cairo_arc(cr, sx, sy, 5.5, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_move_to(cr, sx - 16, sy - 10);
        cairo_show_text(cr, "SATIS");
    }

    /* X-axis start/mid/end dates */
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    cairo_set_font_size(cr, 9.5);
    cairo_move_to(cr, pad_l, pad_t + gh + 18);
    cairo_show_text(cr, series->points[0].date);
    cairo_move_to(cr, pad_l + gw * 0.45, pad_t + gh + 18);
    cairo_show_text(cr, series->points[n / 2].date);
    cairo_move_to(cr, pad_l + gw - 64, pad_t + gh + 18);
    cairo_show_text(cr, series->points[n - 1].date);
}

void sp_chart_draw_sort_bars(cairo_t *cr, int w, int h,
                             const double *values,
                             const char **symbols,
                             size_t count,
                             int hl_a, int hl_b, int hl_c,
                             const char *title) {
    if (!values || count == 0) {
        draw_centered_placeholder(cr, w, h, "Siralama adimlarini gormek icin bir algoritma baslatin.");
        return;
    }

    fill_card_bg(cr, w, h);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.5);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_move_to(cr, 16, 22);
    cairo_show_text(cr, title ? title : "Siralama Gorsellestirmesi");

    double max_v = 1e-9;
    for (size_t i = 0; i < count; ++i) {
        if (values[i] > max_v) max_v = values[i];
    }

    double pad_l = 18.0, pad_r = 18.0, pad_t = 36.0, pad_b = 26.0;
    double gw = (double)w - pad_l - pad_r;
    double gh = (double)h - pad_t - pad_b;
    double bar_step = gw / (double)count;
    double bar_w = bar_step * 0.78;
    if (bar_w < 2.0) bar_w = 2.0;

    for (size_t i = 0; i < count; ++i) {
        double bh = (values[i] / max_v) * gh;
        if (bh < 3.0) bh = 3.0;
        double bx = pad_l + (double)i * bar_step + (bar_step - bar_w) * 0.5;
        double by = pad_t + gh - bh;

        if ((int)i == hl_b) {
            cairo_set_source_rgb(cr, 0.961, 0.620, 0.043); /* Pivot / Mid: Amber */
        } else if ((int)i == hl_a || (int)i == hl_c) {
            cairo_set_source_rgb(cr, 0.937, 0.267, 0.267); /* Active Swap/Bound: Red */
        } else if (hl_a >= 0 && hl_c >= 0 && (int)i >= hl_a && (int)i <= hl_c) {
            cairo_set_source_rgb(cr, 0.133, 0.773, 0.369); /* Active Subarray: Green */
        } else {
            cairo_set_source_rgb(cr, 0.231, 0.510, 0.965); /* Normal: Blue */
        }
        cairo_rectangle(cr, bx, by, bar_w, bh);
        cairo_fill(cr);

        if (symbols && count <= 24) {
            cairo_set_source_rgb(cr, 0.72, 0.78, 0.86);
            cairo_set_font_size(cr, 9.0);
            cairo_move_to(cr, bx, pad_t + gh + 14);
            cairo_show_text(cr, symbols[i]);
        }
    }
}

static double extract_bench_value(const BenchmarkRow *r, BenchChartMetric m) {
    switch (m) {
        case BENCH_CHART_TIME:   return r->avg_ms;
        case BENCH_CHART_MEMORY: return (double)r->aux_memory_bytes / 1024.0;
        case BENCH_CHART_RETURN: return r->solution_value;
        case BENCH_CHART_GAP:    return r->optimality_gap_pct;
        case BENCH_CHART_OPS:    return (double)r->operations;
        default: return r->avg_ms;
    }
}

static const char *bench_unit(BenchChartMetric m) {
    switch (m) {
        case BENCH_CHART_TIME:   return "ms";
        case BENCH_CHART_MEMORY: return "KB";
        case BENCH_CHART_RETURN: return "TL";
        case BENCH_CHART_GAP:    return "%";
        case BENCH_CHART_OPS:    return "op";
        default: return "";
    }
}

void sp_chart_draw_benchmark_metric(cairo_t *cr, int w, int h,
                                    const BenchmarkReport *report,
                                    BenchmarkCategory category,
                                    BenchChartMetric metric,
                                    const char *title) {
    if (!report || report->count == 0) {
        draw_centered_placeholder(cr, w, h, "Benchmark calistirildiginda gercek olcum grafigi burada cizilir.");
        return;
    }

    fill_card_bg(cr, w, h);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.5);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_move_to(cr, 16, 22);
    cairo_show_text(cr, title ? title : "Benchmark Grafigi");

    const char *algos[8];
    size_t n_algos = 0;
    size_t sizes[16];
    size_t n_sizes = 0;
    double max_val = 1e-6;

    for (size_t i = 0; i < report->count; ++i) {
        const BenchmarkRow *r = &report->rows[i];
        if (r->category != category) continue;
        double v = extract_bench_value(r, metric);
        if (v > max_val) max_val = v;

        bool fa = false;
        for (size_t a = 0; a < n_algos; ++a) {
            if (strcmp(algos[a], r->algorithm_name) == 0) { fa = true; break; }
        }
        if (!fa && n_algos < 8) algos[n_algos++] = r->algorithm_name;

        bool fs = false;
        for (size_t s = 0; s < n_sizes; ++s) {
            if (sizes[s] == r->dataset_size) { fs = true; break; }
        }
        if (!fs && n_sizes < 16) sizes[n_sizes++] = r->dataset_size;
    }

    if (n_algos == 0 || n_sizes == 0) {
        draw_centered_placeholder(cr, w, h, "Secili kategori icin benchmark verisi bulunmuyor.");
        return;
    }

    double pad_l = 74.0, pad_r = 22.0, pad_t = 36.0, pad_b = 58.0;
    double gw = (double)w - pad_l - pad_r;
    double gh = (double)h - pad_t - pad_b;
    if (gw < 60.0 || gh < 40.0) return;

    /* Grid & Y-axis labels */
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 9.5);
    for (int g = 0; g <= 4; ++g) {
        double frac = (double)g / 4.0;
        double py = pad_t + gh - frac * gh;
        cairo_set_source_rgba(cr, 0.30, 0.38, 0.50, 0.35);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, pad_l, py);
        cairo_line_to(cr, pad_l + gw, py);
        cairo_stroke(cr);

        char ybuf[40];
        double tick_v = max_val * frac;
        if (tick_v >= 1000000.0) snprintf(ybuf, sizeof(ybuf), "%.1fM", tick_v / 1000000.0);
        else if (tick_v >= 1000.0) snprintf(ybuf, sizeof(ybuf), "%.1fK", tick_v / 1000.0);
        else snprintf(ybuf, sizeof(ybuf), "%.2f %s", tick_v, bench_unit(metric));
        cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
        cairo_move_to(cr, 8, py + 4);
        cairo_show_text(cr, ybuf);
    }

    /* Series lines & points */
    for (size_t a = 0; a < n_algos; ++a) {
        const double *c = kPalette[a % 8];
        cairo_set_source_rgb(cr, c[0], c[1], c[2]);
        cairo_set_line_width(cr, 2.2);
        bool first = true;
        for (size_t s = 0; s < n_sizes; ++s) {
            double v = -1.0;
            for (size_t i = 0; i < report->count; ++i) {
                const BenchmarkRow *r = &report->rows[i];
                if (r->category == category && r->dataset_size == sizes[s] &&
                    strcmp(r->algorithm_name, algos[a]) == 0) {
                    v = extract_bench_value(r, metric);
                    break;
                }
            }
            if (v < 0.0) continue;
            double px = pad_l + ((n_sizes > 1) ? ((double)s / (double)(n_sizes - 1)) * gw : gw * 0.5);
            double py = pad_t + gh - (v / max_val) * gh;
            if (first) {
                cairo_move_to(cr, px, py);
                first = false;
            } else {
                cairo_line_to(cr, px, py);
            }
        }
        cairo_stroke(cr);

        /* Draw points */
        for (size_t s = 0; s < n_sizes; ++s) {
            double v = -1.0;
            for (size_t i = 0; i < report->count; ++i) {
                const BenchmarkRow *r = &report->rows[i];
                if (r->category == category && r->dataset_size == sizes[s] &&
                    strcmp(r->algorithm_name, algos[a]) == 0) {
                    v = extract_bench_value(r, metric);
                    break;
                }
            }
            if (v < 0.0) continue;
            double px = pad_l + ((n_sizes > 1) ? ((double)s / (double)(n_sizes - 1)) * gw : gw * 0.5);
            double py = pad_t + gh - (v / max_val) * gh;
            cairo_arc(cr, px, py, 3.8, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        /* Legend */
        double lx = pad_l + (double)(a % 2) * (gw * 0.50);
        double ly = (double)h - 24.0 + (double)(a / 2) * 14.0;
        cairo_rectangle(cr, lx, ly - 8, 10, 8);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.85, 0.89, 0.94);
        cairo_set_font_size(cr, 10.0);
        cairo_move_to(cr, lx + 14, ly);
        cairo_show_text(cr, algos[a]);
    }

    /* X-axis dataset size ticks */
    cairo_set_source_rgb(cr, 0.65, 0.72, 0.80);
    cairo_set_font_size(cr, 9.5);
    for (size_t s = 0; s < n_sizes; ++s) {
        double px = pad_l + ((n_sizes > 1) ? ((double)s / (double)(n_sizes - 1)) * gw : gw * 0.5);
        char xbuf[24];
        snprintf(xbuf, sizeof(xbuf), "%zu", sizes[s]);
        cairo_move_to(cr, px - 12, pad_t + gh + 15);
        cairo_show_text(cr, xbuf);
    }
}

void sp_chart_draw_trace_step(cairo_t *cr, int w, int h,
                              const AlgoTracer *tracer,
                              size_t current_step,
                              const char *title) {
    if (!tracer || tracer->count == 0) {
        draw_centered_placeholder(cr, w, h, "Adim izi henuz olusturulmadi.");
        return;
    }
    if (current_step >= tracer->count) {
        current_step = tracer->count - 1;
    }

    fill_card_bg(cr, w, h);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.5);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    char hdr[160];
    snprintf(hdr, sizeof(hdr), "%s — Adim %zu / %zu",
             title ? title : "Algoritma Adim Izi", current_step + 1, tracer->count);
    cairo_move_to(cr, 16, 22);
    cairo_show_text(cr, hdr);

    /* Draw rolling window of up to 10 real trace steps around current_step */
    size_t win = 10;
    size_t start = (current_step >= win - 2) ? (current_step - (win - 2)) : 0;
    if (start + win > tracer->count) {
        start = (tracer->count > win) ? (tracer->count - win) : 0;
    }
    size_t end = start + win;
    if (end > tracer->count) end = tracer->count;

    double y = 38.0;
    double row_h = ((double)h - 48.0) / (double)win;
    if (row_h > 28.0) row_h = 28.0;

    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11.0);

    for (size_t i = start; i < end; ++i) {
        const AlgoStep *st = &tracer->steps[i];
        bool active = (i == current_step);
        if (active) {
            cairo_set_source_rgba(cr, 0.231, 0.510, 0.965, 0.28);
            cairo_rectangle(cr, 10, y, (double)w - 20, row_h - 3);
            cairo_fill(cr);
            cairo_set_source_rgb(cr, 0.231, 0.510, 0.965);
            cairo_rectangle(cr, 10, y, 4, row_h - 3);
            cairo_fill(cr);
            cairo_set_source_rgb(cr, 0.98, 0.99, 1.0);
        } else {
            cairo_set_source_rgb(cr, 0.65, 0.72, 0.80);
        }
        char line[160];
        snprintf(line, sizeof(line), "#%03zu | %s", i + 1, st->note);
        cairo_move_to(cr, 20, y + row_h * 0.65);
        cairo_show_text(cr, line);
        y += row_h;
    }
}
