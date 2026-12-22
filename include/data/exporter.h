#ifndef SMARTPORTFOLIO_DATA_EXPORTER_H
#define SMARTPORTFOLIO_DATA_EXPORTER_H

#include "benchmark/benchmark.h"
#include "core/status.h"

/* Exports full benchmark results to UTF-8 CSV. */
SpStatus sp_export_benchmark_csv(const BenchmarkReport *report, const char *filepath);

/*
 * Generates an academic multi-page vector PDF report using Cairo's built-in
 * cairo-pdf backend (available whenever built with Cairo).
 */
SpStatus sp_export_benchmark_pdf(const BenchmarkReport *report, const char *filepath);

#endif /* SMARTPORTFOLIO_DATA_EXPORTER_H */
