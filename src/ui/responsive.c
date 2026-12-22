#include "ui/responsive.h"
#include <string.h>

GtkWidget *sp_ui_page_scroll_new(GtkWidget **out_page_box) {
    GtkWidget *scroll = gtk_scrolled_window_new();
    /* Strictly disable horizontal scrollbar; allow vertical scrolling only. */
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_width(GTK_SCROLLED_WINDOW(scroll), FALSE);
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_widget_set_hexpand(page, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    if (out_page_box) {
        *out_page_box = page;
    }
    return scroll;
}

GtkWidget *sp_ui_flow_new(guint min_cols, guint max_cols, guint spacing, gboolean homogeneous) {
    GtkWidget *flow = gtk_flow_box_new();
    gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(flow), GTK_SELECTION_NONE);
    gtk_flow_box_set_min_children_per_line(GTK_FLOW_BOX(flow), min_cols);
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), max_cols);
    gtk_flow_box_set_column_spacing(GTK_FLOW_BOX(flow), spacing);
    gtk_flow_box_set_row_spacing(GTK_FLOW_BOX(flow), spacing);
    gtk_flow_box_set_homogeneous(GTK_FLOW_BOX(flow), homogeneous);
    gtk_widget_set_hexpand(flow, TRUE);
    gtk_widget_add_css_class(flow, "sp-flow");
    return flow;
}

void sp_ui_flow_append(GtkWidget *flow, GtkWidget *child) {
    GtkWidget *item = gtk_flow_box_child_new();
    gtk_widget_set_focusable(item, FALSE);
    gtk_widget_add_css_class(item, "sp-flow-child");
    gtk_flow_box_child_set_child(GTK_FLOW_BOX_CHILD(item), child);
    gtk_flow_box_append(GTK_FLOW_BOX(flow), item);
}

GtkWidget *sp_ui_wrap_label_new(const char *text, const char *css_class) {
    GtkWidget *lbl = gtk_label_new(text ? text : "");
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_label_set_yalign(GTK_LABEL(lbl), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(lbl), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(lbl), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_width_chars(GTK_LABEL(lbl), 8);
    gtk_widget_set_hexpand(lbl, TRUE);
    if (css_class && *css_class) {
        gtk_widget_add_css_class(lbl, css_class);
    }
    return lbl;
}

GtkWidget *sp_ui_table_new(void) {
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 2);
    gtk_widget_set_hexpand(grid, TRUE);
    gtk_widget_add_css_class(grid, "sp-grid-table");
    return grid;
}

void sp_ui_table_clear(GtkWidget *grid) {
    GtkWidget *child = gtk_widget_get_first_child(grid);
    while (child) {
        GtkWidget *next = gtk_widget_get_next_sibling(child);
        gtk_grid_remove(GTK_GRID(grid), child);
        child = next;
    }
}

void sp_ui_table_add_header(GtkWidget *grid, const char *const *cols, int n_cols) {
    for (int c = 0; c < n_cols; ++c) {
        GtkWidget *lbl = gtk_label_new(cols[c] ? cols[c] : "");
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
        gtk_label_set_width_chars(GTK_LABEL(lbl), 4);
        gtk_widget_set_hexpand(lbl, TRUE);
        gtk_widget_add_css_class(lbl, "sp-tbl-hdr-cell");
        gtk_grid_attach(GTK_GRID(grid), lbl, c, 0, 1, 1);
    }
}

void sp_ui_table_add_row(GtkWidget *grid, int row_idx, const char *const *cols, int n_cols, const char *row_css) {
    for (int c = 0; c < n_cols; ++c) {
        GtkWidget *lbl = gtk_label_new(cols[c] ? cols[c] : "");
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
        gtk_label_set_width_chars(GTK_LABEL(lbl), 4);
        gtk_widget_set_hexpand(lbl, TRUE);
        gtk_widget_add_css_class(lbl, (row_idx % 2 == 1) ? "sp-tbl-cell-alt" : "sp-tbl-cell");
        if (row_css && *row_css) {
            gtk_widget_add_css_class(lbl, row_css);
        }
        gtk_grid_attach(GTK_GRID(grid), lbl, c, row_idx, 1, 1);
    }
}
