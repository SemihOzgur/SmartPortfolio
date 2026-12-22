#include "ui/views.h"
#include <stdio.h>

static const char *kPageIds[7] = {
    "dashboard", "portfolio", "profit", "sorting", "benchmark", "data", "guide"
};

static const char *kNavLabels[7] = {
    "Genel Bakis",
    "Portfoy Optimizasyonu",
    "Maksimum Kazanc",
    "Siralama Algoritmalari",
    "Benchmark Laboratuvari",
    "Veri Yonetimi",
    "Algoritma Rehberi"
};

static void on_nav_selected(GtkListBox *box, GtkListBoxRow *row, gpointer ud) {
    (void)box;
    AppState *state = (AppState *)ud;
    if (!row || !state->stack) return;
    int idx = gtk_list_box_row_get_index(row);
    if (idx >= 0 && idx < 7) {
        gtk_stack_set_visible_child_name(state->stack, kPageIds[idx]);
    }
}

GtkWidget *sp_main_window_create(GtkApplication *app, AppState *state) {
    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "SmartPortfolio — Algorithm Laboratory");
    gtk_window_set_default_size(GTK_WINDOW(win), 1160, 760);
    gtk_window_set_resizable(GTK_WINDOW(win), TRUE);
    state->window = GTK_WINDOW(win);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(root, "sp-root");
    gtk_window_set_child(GTK_WINDOW(win), root);

    /* Left Navigation Sidebar */
    GtkWidget *sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_size_request(sidebar, 206, -1);
    gtk_widget_add_css_class(sidebar, "sp-sidebar");

    GtkWidget *brand = gtk_label_new("SMARTPORTFOLIO");
    gtk_label_set_xalign(GTK_LABEL(brand), 0.0f);
    gtk_widget_add_css_class(brand, "sp-brand-title");
    gtk_box_append(GTK_BOX(sidebar), brand);

    GtkWidget *bsub = gtk_label_new("C17 Algorithm Laboratory");
    gtk_label_set_xalign(GTK_LABEL(bsub), 0.0f);
    gtk_widget_add_css_class(bsub, "sp-brand-subtitle");
    gtk_box_append(GTK_BOX(sidebar), bsub);

    GtkWidget *sec = gtk_label_new("MODULLER");
    gtk_label_set_xalign(GTK_LABEL(sec), 0.0f);
    gtk_widget_add_css_class(sec, "sp-nav-section");
    gtk_box_append(GTK_BOX(sidebar), sec);

    GtkWidget *nav = gtk_list_box_new();
    gtk_widget_add_css_class(nav, "sp-nav-list");
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(nav), GTK_SELECTION_SINGLE);
    state->nav_list = GTK_LIST_BOX(nav);

    for (int i = 0; i < 7; ++i) {
        GtkWidget *lbl = gtk_label_new(kNavLabels[i]);
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
        gtk_list_box_append(GTK_LIST_BOX(nav), lbl);
    }
    g_signal_connect(nav, "row-selected", G_CALLBACK(on_nav_selected), state);
    gtk_box_append(GTK_BOX(sidebar), nav);

    GtkWidget *spacer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(sidebar), spacer);

    GtkWidget *foot = gtk_label_new("Pure C17 | GTK4 + Cairo\nAkademik Deney Platformu");
    gtk_label_set_xalign(GTK_LABEL(foot), 0.0f);
    gtk_widget_add_css_class(foot, "sp-muted");
    gtk_box_append(GTK_BOX(sidebar), foot);

    gtk_box_append(GTK_BOX(root), sidebar);

    /* Right Main Content Stack */
    GtkWidget *stack = gtk_stack_new();
    gtk_stack_set_hhomogeneous(GTK_STACK(stack), FALSE);
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(stack), 120);
    gtk_widget_set_hexpand(stack, TRUE);
    gtk_widget_set_vexpand(stack, TRUE);
    state->stack = GTK_STACK(stack);

    gtk_stack_add_named(GTK_STACK(stack), sp_dashboard_view_create(state), "dashboard");
    gtk_stack_add_named(GTK_STACK(stack), sp_portfolio_view_create(state), "portfolio");
    gtk_stack_add_named(GTK_STACK(stack), sp_profit_view_create(state), "profit");
    gtk_stack_add_named(GTK_STACK(stack), sp_sorting_view_create(state), "sorting");
    gtk_stack_add_named(GTK_STACK(stack), sp_benchmark_view_create(state), "benchmark");
    gtk_stack_add_named(GTK_STACK(stack), sp_data_view_create(state), "data");
    gtk_stack_add_named(GTK_STACK(stack), sp_guide_view_create(state), "guide");

    gtk_box_append(GTK_BOX(root), stack);

    GtkListBoxRow *first = gtk_list_box_get_row_at_index(GTK_LIST_BOX(nav), 0);
    if (first) {
        gtk_list_box_select_row(GTK_LIST_BOX(nav), first);
    }

    return win;
}
