#include "data/exporter.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef SP_HAVE_CAIRO
#include <cairo.h>
#include <cairo-pdf.h>
#endif

static const char *cat_name(BenchmarkCategory c) {
    switch (c) {
        case BENCH_CAT_PORTFOLIO: return "Portfoy Optimizasyonu";
        case BENCH_CAT_SUBARRAY: return "Maksimum Kazanc";
        case BENCH_CAT_SORTING: return "Siralama";
        default: return "Diger";
    }
}

SpStatus sp_export_benchmark_csv(const BenchmarkReport *report, const char *filepath) {
    if (!report || !filepath) {
        return SP_ERR_INVALID_ARG;
    }
    if (report->count == 0) {
        return SP_ERR_EMPTY;
    }

    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        return SP_ERR_IO;
    }

    fprintf(fp,
            "category,algorithm,time_complexity,space_complexity,dataset_size,repeats,"
            "min_ms,avg_ms,max_ms,aux_memory_kb,input_memory_kb,operations,solution_value,"
            "optimality_gap_pct,verified\n");

    for (size_t i = 0; i < report->count; ++i) {
        const BenchmarkRow *r = &report->rows[i];
        fprintf(fp,
                "\"%s\",\"%s\",\"%s\",\"%s\",%zu,%d,%.4f,%.4f,%.4f,%.2f,%.2f,%llu,%.2f,%.4f,%s\n",
                cat_name(r->category),
                r->algorithm_name,
                r->time_complexity,
                r->space_complexity,
                r->dataset_size,
                r->repeats,
                r->min_ms,
                r->avg_ms,
                r->max_ms,
                (double)r->aux_memory_bytes / 1024.0,
                (double)r->input_memory_bytes / 1024.0,
                (unsigned long long)r->operations,
                r->solution_value,
                r->optimality_gap_pct,
                r->verified ? "TRUE" : "FALSE");
    }

    fclose(fp);
    return SP_OK;
}

#ifdef SP_HAVE_CAIRO

static void pdf_draw_chart(cairo_t *cr,
                           const BenchmarkReport *report,
                           BenchmarkCategory cat,
                           const char *title,
                           double x, double y, double w, double h) {
    /* Panel frame */
    cairo_set_source_rgb(cr, 0.96, 0.97, 0.99);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.78, 0.82, 0.88);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, x, y, w, h);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.0);
    cairo_set_source_rgb(cr, 0.08, 0.12, 0.20);
    cairo_move_to(cr, x + 12, y + 18);
    cairo_show_text(cr, title);

    /* Collect unique algorithm names & sizes for this category */
    const char *algos[6];
    size_t n_algos = 0;
    size_t sizes[16];
    size_t n_sizes = 0;
    double max_ms = 0.001;

    for (size_t i = 0; i < report->count; ++i) {
        const BenchmarkRow *r = &report->rows[i];
        if (r->category != cat) continue;
        if (r->avg_ms > max_ms) max_ms = r->avg_ms;

        bool found_a = false;
        for (size_t a = 0; a < n_algos; ++a) {
            if (strcmp(algos[a], r->algorithm_name) == 0) { found_a = true; break; }
        }
        if (!found_a && n_algos < 6) algos[n_algos++] = r->algorithm_name;

        bool found_s = false;
        for (size_t s = 0; s < n_sizes; ++s) {
            if (sizes[s] == r->dataset_size) { found_s = true; break; }
        }
        if (!found_s && n_sizes < 16) sizes[n_sizes++] = r->dataset_size;
    }

    if (n_algos == 0 || n_sizes == 0) {
        cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 9.5);
        cairo_set_source_rgb(cr, 0.45, 0.50, 0.58);
        cairo_move_to(cr, x + 16, y + h / 2.0);
        cairo_show_text(cr, "Bu kategori icin benchmark verisi yok.");
        return;
    }

    double gx = x + 48.0, gy = y + 30.0, gw = w - 66.0, gh = h - 62.0;
    cairo_set_source_rgb(cr, 0.30, 0.35, 0.42);
    cairo_set_line_width(cr, 0.8);
    cairo_move_to(cr, gx, gy);
    cairo_line_to(cr, gx, gy + gh);
    cairo_line_to(cr, gx + gw, gy + gh);
    cairo_stroke(cr);

    /* Horizontal grid + y labels */
    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 8.0);
    for (int t = 0; t <= 4; ++t) {
        double frac = (double)t / 4.0;
        double py = gy + gh - frac * gh;
        cairo_set_source_rgba(cr, 0.70, 0.75, 0.82, 0.6);
        cairo_set_line_width(cr, 0.5);
        cairo_move_to(cr, gx, py);
        cairo_line_to(cr, gx + gw, py);
        cairo_stroke(cr);

        char lbl[32];
        snprintf(lbl, sizeof(lbl), "%.2f ms", max_ms * frac);
        cairo_set_source_rgb(cr, 0.25, 0.30, 0.38);
        cairo_move_to(cr, x + 6, py + 3);
        cairo_show_text(cr, lbl);
    }

    static const double kColors[6][3] = {
        {0.23, 0.51, 0.96}, /* Blue */
        {0.13, 0.77, 0.37}, /* Green */
        {0.94, 0.27, 0.27}, /* Red */
        {0.96, 0.62, 0.04}, /* Amber */
        {0.66, 0.33, 0.97}, /* Purple */
        {0.02, 0.71, 0.83}  /* Cyan */
    };

    for (size_t a = 0; a < n_algos; ++a) {
        cairo_set_source_rgb(cr, kColors[a][0], kColors[a][1], kColors[a][2]);
        cairo_set_line_width(cr, 1.8);
        bool first = true;
        for (size_t s = 0; s < n_sizes; ++s) {
            double val = -1.0;
            for (size_t i = 0; i < report->count; ++i) {
                const BenchmarkRow *r = &report->rows[i];
                if (r->category == cat && r->dataset_size == sizes[s] &&
                    strcmp(r->algorithm_name, algos[a]) == 0) {
                    val = r->avg_ms;
                    break;
                }
            }
            if (val < 0.0) continue;
            double px = gx + ((n_sizes > 1) ? ((double)s / (double)(n_sizes - 1)) * gw : gw * 0.5);
            double py = gy + gh - (val / max_ms) * gh;
            if (first) {
                cairo_move_to(cr, px, py);
                first = false;
            } else {
                cairo_line_to(cr, px, py);
            }
        }
        cairo_stroke(cr);

        /* Legend */
        double lx = gx + (double)(a % 2) * (gw * 0.52);
        double ly = y + h - 18.0 + (double)(a / 2) * 10.0;
        cairo_rectangle(cr, lx, ly - 6, 8, 6);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.15, 0.20, 0.28);
        cairo_move_to(cr, lx + 12, ly);
        cairo_show_text(cr, algos[a]);
    }

    /* X axis size labels */
    cairo_set_source_rgb(cr, 0.25, 0.30, 0.38);
    for (size_t s = 0; s < n_sizes; ++s) {
        double px = gx + ((n_sizes > 1) ? ((double)s / (double)(n_sizes - 1)) * gw : gw * 0.5);
        char slbl[24];
        snprintf(slbl, sizeof(slbl), "%zu", sizes[s]);
        cairo_move_to(cr, px - 10, gy + gh + 11);
        cairo_show_text(cr, slbl);
    }
}

SpStatus sp_export_benchmark_pdf(const BenchmarkReport *report, const char *filepath) {
    if (!report || !filepath) {
        return SP_ERR_INVALID_ARG;
    }
    if (report->count == 0) {
        return SP_ERR_EMPTY;
    }

    /* A4 portrait in points: 595 x 842 */
    const double page_w = 595.0;
    const double page_h = 842.0;

    cairo_surface_t *surface = cairo_pdf_surface_create(filepath, page_w, page_h);
    if (cairo_surface_status(surface) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(surface);
        return SP_ERR_IO;
    }

    cairo_t *cr = cairo_create(surface);

    /* ================= PAGE 1: HEADER & SUMMARY TABLE ================= */
    cairo_set_source_rgb(cr, 0.06, 0.08, 0.11);
    cairo_rectangle(cr, 0, 0, page_w, 86);
    cairo_fill(cr);

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 18.0);
    cairo_set_source_rgb(cr, 0.97, 0.98, 0.99);
    cairo_move_to(cr, 36, 36);
    cairo_show_text(cr, "SmartPortfolio — Akademik Benchmark Raporu");

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 9.5);
    cairo_set_source_rgb(cr, 0.58, 0.64, 0.72);
    char meta[256];
    snprintf(meta, sizeof(meta),
             "Derleyici: %s | Seed: %llu | Isinma: %d | Tekrar: %d | Butce: %.0f TL | Risk <= %.1f",
             report->compiler_info,
             (unsigned long long)report->seed,
             report->warmup_runs,
             report->measure_runs,
             report->portfolio_budget,
             report->portfolio_risk_limit);
    cairo_move_to(cr, 36, 58);
    cairo_show_text(cr, meta);

    cairo_move_to(cr, 36, 74);
    cairo_show_text(cr, "Tum olcumler gercek C17 algoritma calistirmalarindan (CLOCK_MONOTONIC, arayuz cizimi haric) alinmistir.");

    /* Results Table */
    double ty = 112.0;
    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgb(cr, 0.08, 0.12, 0.20);
    cairo_move_to(cr, 36, ty);
    cairo_show_text(cr, "1. Deneysel Performans Tablosu");
    ty += 12.0;

    /* Table Header Bar */
    cairo_set_source_rgb(cr, 0.14, 0.20, 0.30);
    cairo_rectangle(cr, 36, ty, page_w - 72, 18);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_set_font_size(cr, 8.0);
    cairo_move_to(cr, 40, ty + 12); cairo_show_text(cr, "Algoritma");
    cairo_move_to(cr, 178, ty + 12); cairo_show_text(cr, "Karmasiklik");
    cairo_move_to(cr, 240, ty + 12); cairo_show_text(cr, "n");
    cairo_move_to(cr, 276, ty + 12); cairo_show_text(cr, "Ort (ms)");
    cairo_move_to(cr, 326, ty + 12); cairo_show_text(cr, "Min/Max");
    cairo_move_to(cr, 398, ty + 12); cairo_show_text(cr, "Ek Bellek");
    cairo_move_to(cr, 456, ty + 12); cairo_show_text(cr, "Islem");
    cairo_move_to(cr, 512, ty + 12); cairo_show_text(cr, "Acik/Durum");
    ty += 18.0;

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    for (size_t i = 0; i < report->count; ++i) {
        if (ty > page_h - 60.0) {
            cairo_show_page(cr);
            ty = 48.0;
        }
        const BenchmarkRow *r = &report->rows[i];
        if (i % 2 == 1) {
            cairo_set_source_rgb(cr, 0.95, 0.96, 0.98);
            cairo_rectangle(cr, 36, ty, page_w - 72, 16);
            cairo_fill(cr);
        }
        cairo_set_source_rgb(cr, 0.10, 0.14, 0.22);
        cairo_set_font_size(cr, 7.8);

        char buf[64];
        cairo_move_to(cr, 40, ty + 11); cairo_show_text(cr, r->algorithm_name);
        cairo_move_to(cr, 178, ty + 11); cairo_show_text(cr, r->time_complexity);
        snprintf(buf, sizeof(buf), "%zu", r->dataset_size);
        cairo_move_to(cr, 240, ty + 11); cairo_show_text(cr, buf);
        snprintf(buf, sizeof(buf), "%.3f", r->avg_ms);
        cairo_move_to(cr, 276, ty + 11); cairo_show_text(cr, buf);
        snprintf(buf, sizeof(buf), "%.2f/%.2f", r->min_ms, r->max_ms);
        cairo_move_to(cr, 326, ty + 11); cairo_show_text(cr, buf);
        snprintf(buf, sizeof(buf), "%.1f KB", (double)r->aux_memory_bytes / 1024.0);
        cairo_move_to(cr, 398, ty + 11); cairo_show_text(cr, buf);
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)r->operations);
        cairo_move_to(cr, 456, ty + 11); cairo_show_text(cr, buf);
        if (r->optimality_gap_pct > 0.0001) {
            snprintf(buf, sizeof(buf), "%%%.2f %s", r->optimality_gap_pct, r->verified ? "OK" : "ERR");
        } else {
            snprintf(buf, sizeof(buf), "%s", r->verified ? "DOGRULANDI" : "HATA");
        }
        cairo_move_to(cr, 512, ty + 11); cairo_show_text(cr, buf);
        ty += 16.0;
    }

    /* ================= PAGE 2: VECTOR PERFORMANCE CHARTS & EVALUATION ================= */
    cairo_show_page(cr);

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    cairo_set_source_rgb(cr, 0.08, 0.12, 0.20);
    cairo_move_to(cr, 36, 44);
    cairo_show_text(cr, "2. Performans Grafikleri (Veri Buyuklugu / Ortalama Sure)");

    pdf_draw_chart(cr, report, BENCH_CAT_PORTFOLIO,
                   "Modul A: Portfoy Optimizasyonu (DP vs Greedy)", 36, 58, 523, 195);
    pdf_draw_chart(cr, report, BENCH_CAT_SUBARRAY,
                   "Modul B: Maksimum Kazanc Penceresi (Kadane vs Divide & Conquer)", 36, 268, 523, 195);
    pdf_draw_chart(cr, report, BENCH_CAT_SORTING,
                   "Modul C: Siralama Algoritmalari (Merge Sort vs Quick Sort)", 36, 478, 523, 195);

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.0);
    cairo_set_source_rgb(cr, 0.08, 0.12, 0.20);
    cairo_move_to(cr, 36, 698);
    cairo_show_text(cr, "3. Akademik Degerlendirme");

    cairo_select_font_face(cr, "Helvetica", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 8.8);
    cairo_set_source_rgb(cr, 0.18, 0.22, 0.30);
    const char *notes[] = {
        "- 0/1 Knapsack DP, tum kombinasyonlari alt problemlere ayirarak kesin optimal cozumu garanti eder; ancak O(nW) zamani kapasiteye duyarlidir.",
        "- 0/1 Greedy sezgiseli O(n log n) ile cok hizlidir ancak kesirli alim olmadiginda DP'ye karsi pozitif optimalite acigi uretebilir.",
        "- Fractional Knapsack (Getiri/Maliyet), bolunebilir varliklarda kesin optimaldir; Getiri/Risk stratejisi ise risk-ayarli bir sezgiseldir.",
        "- Kadane O(n) zaman ve O(1) ek bellekle Divide & Conquer O(n log n) ile birebir ayni maksimum kazanci cok daha hizli bulur.",
        "- Quick Sort (Median-of-Three, 3-yollu partition) yerinde (0 byte heap) calisir; Merge Sort O(n) ek bellekle kararlilik ve kesin O(n log n) garantiler."
    };
    double ny = 716.0;
    for (size_t k = 0; k < sizeof(notes) / sizeof(notes[0]); ++k) {
        cairo_move_to(cr, 36, ny);
        cairo_show_text(cr, notes[k]);
        ny += 16.0;
    }

    cairo_show_page(cr);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return SP_OK;
}

#else

SpStatus sp_export_benchmark_pdf(const BenchmarkReport *report, const char *filepath) {
    (void)report;
    (void)filepath;
    return SP_ERR_IO;
}

#endif
