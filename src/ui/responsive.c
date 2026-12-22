#include "ui/responsive.h"
#include <string.h>

GtkWidget *sp_ui_page_scroll_new(GtkWidget **out_page_box) {
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER,
                                   GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_propagate_natural_width(GTK_SCROLLED_WINDOW(scroll), FALSE);
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_widget_set_hexpand(page, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    if (out_page_box) {
        *out_page_box = page;
    }
    return scroll;
}

GtkWidget *sp_ui_page_header_new(const char *title,
                                 const char *subtitle,
                                 GtkWidget **out_subtitle_lbl,
                                 GtkWidget *right_widget) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_hexpand(row, TRUE);

    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    gtk_widget_set_hexpand(left, TRUE);
    gtk_box_append(GTK_BOX(left), sp_ui_wrap_label_new(title, "sp-page-title"));

    GtkWidget *sub = sp_ui_wrap_label_new(subtitle ? subtitle : "", "sp-page-subtitle");
    gtk_box_append(GTK_BOX(left), sub);
    if (out_subtitle_lbl) {
        *out_subtitle_lbl = sub;
    }
    gtk_box_append(GTK_BOX(row), left);

    if (right_widget) {
        gtk_widget_set_valign(right_widget, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(row), right_widget);
    }
    return row;
}

GtkWidget *sp_ui_field_new(const char *label_text, GtkWidget *input_widget) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    GtkWidget *lbl = gtk_label_new(label_text ? label_text : "");
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_widget_add_css_class(lbl, "sp-field-label");
    gtk_box_append(GTK_BOX(box), lbl);
    gtk_box_append(GTK_BOX(box), input_widget);
    return box;
}

GtkWidget *sp_ui_kpi_card_new(const char *title,
                              const char *initial_value,
                              const char *val_css,
                              GtkWidget **out_val_lbl,
                              GtkWidget **out_hint_lbl) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    gtk_widget_add_css_class(card, "sp-kpi-card");
    gtk_widget_set_hexpand(card, TRUE);

    GtkWidget *l1 = gtk_label_new(title ? title : "");
    gtk_label_set_xalign(GTK_LABEL(l1), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(l1), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(l1, "sp-kpi-label");
    gtk_box_append(GTK_BOX(card), l1);

    GtkWidget *l2 = gtk_label_new(initial_value ? initial_value : "-");
    gtk_label_set_xalign(GTK_LABEL(l2), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(l2), PANGO_ELLIPSIZE_END);
    gtk_widget_add_css_class(l2, val_css ? val_css : "sp-kpi-value");
    gtk_box_append(GTK_BOX(card), l2);
    if (out_val_lbl) {
        *out_val_lbl = l2;
    }

    if (out_hint_lbl) {
        GtkWidget *l3 = gtk_label_new("");
        gtk_label_set_xalign(GTK_LABEL(l3), 0.0f);
        gtk_label_set_ellipsize(GTK_LABEL(l3), PANGO_ELLIPSIZE_END);
        gtk_widget_add_css_class(l3, "sp-kpi-hint");
        gtk_box_append(GTK_BOX(card), l3);
        *out_hint_lbl = l3;
    }

    return card;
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
