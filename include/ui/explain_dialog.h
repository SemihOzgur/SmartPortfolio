#ifndef SMARTPORTFOLIO_UI_EXPLAIN_DIALOG_H
#define SMARTPORTFOLIO_UI_EXPLAIN_DIALOG_H

#include "algorithms/algo_catalog.h"
#include "core/algo_trace.h"
#include <gtk/gtk.h>

/*
 * Opens the interactive Academic Presentation ("Nasil Calisir?") window for an
 * algorithm: theory, pseudocode, complexity, pros/cons, and real step animation.
 */
void sp_show_explain_dialog(GtkWindow *parent,
                            AlgoId algo_id,
                            const AlgoTracer *optional_tracer,
                            const char *live_result_summary);

#endif /* SMARTPORTFOLIO_UI_EXPLAIN_DIALOG_H */
