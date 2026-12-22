#ifndef SMARTPORTFOLIO_UI_RESPONSIVE_H
#define SMARTPORTFOLIO_UI_RESPONSIVE_H

#include <gtk/gtk.h>
#include <stdbool.h>

/* Creates a vertically scrollable container that NEVER scrolls horizontally. */
GtkWidget *sp_ui_page_scroll_new(GtkWidget **out_page_box);

/* Creates a clean page header with title, subtitle, and optional right-aligned action button. */
GtkWidget *sp_ui_page_header_new(const char *title,
                                 const char *subtitle,
                                 GtkWidget **out_subtitle_lbl,
                                 GtkWidget *right_widget);

/* Creates a labeled form field container (small muted label above input widget). */
GtkWidget *sp_ui_field_new(const char *label_text, GtkWidget *input_widget);

/* Creates a clean KPI card with title, big value, and optional hint line. */
GtkWidget *sp_ui_kpi_card_new(const char *title,
                              const char *initial_value,
                              const char *val_css,
                              GtkWidget **out_val_lbl,
                              GtkWidget **out_hint_lbl);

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
