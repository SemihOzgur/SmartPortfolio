#ifndef SMARTPORTFOLIO_UI_RESPONSIVE_H
#define SMARTPORTFOLIO_UI_RESPONSIVE_H

#include <gtk/gtk.h>
#include <stdbool.h>

/* Creates a vertically scrollable container that NEVER scrolls horizontally. */
GtkWidget *sp_ui_page_scroll_new(GtkWidget **out_page_box);

/* Creates a non-selectable responsive FlowBox that wraps children when window shrinks. */
GtkWidget *sp_ui_flow_new(guint min_cols, guint max_cols, guint spacing, gboolean homogeneous);

/* Wraps a widget into a clean non-focusable FlowBoxChild and appends it. */
void sp_ui_flow_append(GtkWidget *flow, GtkWidget *child);

/* Creates a wrapping label that never forces horizontal window expansion. */
GtkWidget *sp_ui_wrap_label_new(const char *text, const char *css_class);

/* Creates a responsive table grid (no horizontal overflow) with styled headers. */
GtkWidget *sp_ui_table_new(void);
void       sp_ui_table_clear(GtkWidget *grid);
void       sp_ui_table_add_header(GtkWidget *grid, const char *const *cols, int n_cols);
void       sp_ui_table_add_row(GtkWidget *grid, int row_idx, const char *const *cols, int n_cols, const char *row_css);

#endif /* SMARTPORTFOLIO_UI_RESPONSIVE_H */
