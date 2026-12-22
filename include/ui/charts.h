#ifndef SMARTPORTFOLIO_UI_CHARTS_H
#define SMARTPORTFOLIO_UI_CHARTS_H

#include "benchmark/benchmark.h"
#include "core/algo_trace.h"
#include "models/asset.h"
#include "models/portfolio_result.h"
#include "models/price_data.h"
#include "models/subarray_result.h"
#include <cairo.h>
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    BENCH_CHART_TIME = 0,
    BENCH_CHART_MEMORY,
    BENCH_CHART_RETURN,
    BENCH_CHART_GAP,
    BENCH_CHART_OPS
} BenchChartMetric;

/* Shared dark-terminal Cairo drawing routines */
void sp_chart_draw_portfolio_allocation(cairo_t *cr, int w, int h, const PortfolioResult *res);
void sp_chart_draw_portfolio_comparison(cairo_t *cr, int w, int h, const PortfolioComparison *cmp);
void sp_chart_draw_price_and_window(cairo_t *cr, int w, int h,
                                    const PriceSeries *series,
                                    const SubarrayResult *res,
                                    int highlight_step_day);
void sp_chart_draw_sort_bars(cairo_t *cr, int w, int h,
                             const double *values,
                             const char **symbols,
                             size_t count,
                             int hl_a, int hl_b, int hl_c,
                             const char *title);
void sp_chart_draw_benchmark_metric(cairo_t *cr, int w, int h,
                                    const BenchmarkReport *report,
                                    BenchmarkCategory category,
                                    BenchChartMetric metric,
                                    const char *title);
void sp_chart_draw_trace_step(cairo_t *cr, int w, int h,
                              const AlgoTracer *tracer,
                              size_t current_step,
                              const char *title);

#endif /* SMARTPORTFOLIO_UI_CHARTS_H */
