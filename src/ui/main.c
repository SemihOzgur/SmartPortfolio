#include "ui/app_state.h"
#include "algorithms/algo_catalog.h"
#include "benchmark/benchmark.h"
#include "ui/explain_dialog.h"
#include "ui/theme.h"
#include "ui/views.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>

static AppState g_app_state;
static const char *g_capture_dir = NULL;
static int g_capture_step = 0;

static void save_widget_png(GtkWidget *widget, const char *filename) {
    if (!widget || !g_capture_dir || !filename) return;
    int w = gtk_widget_get_width(widget);
    int h = gtk_widget_get_height(widget);
    if (w <= 0 || h <= 0) return;

    GdkPaintable *paintable = gtk_widget_paintable_new(widget);
    GtkSnapshot *snap = gtk_snapshot_new();
    gdk_paintable_snapshot(paintable, snap, (double)w, (double)h);
    GskRenderNode *node = gtk_snapshot_free_to_node(snap);
    g_object_unref(paintable);
    if (!node) return;

    GskRenderer *renderer = gsk_cairo_renderer_new();
    if (gsk_renderer_realize_for_display(renderer, gdk_display_get_default(), NULL)) {
        graphene_rect_t bounds = GRAPHENE_RECT_INIT(0.0f, 0.0f, (float)w, (float)h);
        GdkTexture *tex = gsk_renderer_render_texture(renderer, node, &bounds);
        if (tex) {
            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", g_capture_dir, filename);
            gdk_texture_save_to_png(tex, fullpath);
            g_object_unref(tex);
        }
        gsk_renderer_unrealize(renderer);
    }
    g_object_unref(renderer);
    gsk_render_node_unref(node);
}

static gboolean on_capture_timer(gpointer user_data) {
    GtkApplication *app = GTK_APPLICATION(user_data);
    GtkWidget *win = GTK_WIDGET(g_app_state.window);

    switch (g_capture_step) {
        case 0:
            sp_app_state_navigate(&g_app_state, "dashboard");
            break;
        case 1:
            save_widget_png(win, "01_dashboard.png");
            sp_app_state_navigate(&g_app_state, "portfolio");
            if (g_app_state.portfolio_notebook)
                gtk_notebook_set_current_page(GTK_NOTEBOOK(g_app_state.portfolio_notebook), 0);
            break;
        case 2:
            save_widget_png(win, "02_portfolio_overview.png");
            if (g_app_state.portfolio_notebook)
                gtk_notebook_set_current_page(GTK_NOTEBOOK(g_app_state.portfolio_notebook), 1);
            break;
        case 3:
            save_widget_png(win, "03_portfolio_steps.png");
            if (g_app_state.portfolio_notebook)
                gtk_notebook_set_current_page(GTK_NOTEBOOK(g_app_state.portfolio_notebook), 2);
            break;
        case 4:
            save_widget_png(win, "04_portfolio_comparison.png");
            sp_app_state_navigate(&g_app_state, "profit");
            break;
        case 5:
            save_widget_png(win, "05_profit_window.png");
            sp_app_state_navigate(&g_app_state, "sorting");
            if (g_app_state.sorting_notebook)
                gtk_notebook_set_current_page(GTK_NOTEBOOK(g_app_state.sorting_notebook), 0);
            break;
        case 6:
            save_widget_png(win, "06_sorting_comparison.png");
            if (g_app_state.sorting_notebook)
                gtk_notebook_set_current_page(GTK_NOTEBOOK(g_app_state.sorting_notebook), 1);
            break;
        case 7:
            save_widget_png(win, "07_sorting_animation.png");
            /* Run a real benchmark (100..50000) so the Benchmark view shows genuine measured charts */
            {
                const size_t sizes[] = { 100, 1000, 5000, 10000, 50000 };
                BenchmarkConfig cfg = {
                    .sizes = sizes,
                    .size_count = 5,
                    .seed = 2026ULL,
                    .warmup_runs = 1,
                    .measure_runs = 5,
                    .portfolio_budget = g_app_state.current_budget,
                    .portfolio_risk_limit = g_app_state.current_risk_limit,
                    .sort_key = SORT_KEY_VOLUME,
                    .run_portfolio = true,
                    .run_subarray = true,
                    .run_sorting = true
                };
                if (sp_benchmark_run(&cfg, &g_app_state.last_benchmark, NULL, NULL) == SP_OK) {
                    g_app_state.has_benchmark = true;
                    sp_benchmark_view_refresh(&g_app_state);
                }
            }
            sp_app_state_navigate(&g_app_state, "benchmark");
            break;
        case 8:
            save_widget_png(win, "08_benchmark_lab.png");
            sp_app_state_navigate(&g_app_state, "data");
            break;
        case 9:
            save_widget_png(win, "09_data_management.png");
            sp_app_state_navigate(&g_app_state, "guide");
            break;
        case 10:
            save_widget_png(win, "10_algorithm_guide.png");
            sp_show_explain_dialog(g_app_state.window, ALGO_ID_KNAPSACK_DP, NULL,
                                   g_app_state.has_portfolio_cmp
                                   ? g_app_state.last_portfolio_cmp.dp_01.summary_explanation
                                   : NULL);
            break;
        case 11: {
            GListModel *wins = gtk_window_get_toplevels();
            guint n = g_list_model_get_n_items(wins);
            for (guint i = 0; i < n; ++i) {
                GtkWidget *w = GTK_WIDGET(g_list_model_get_item(wins, i));
                if (w && w != win) {
                    save_widget_png(w, "11_presentation_dialog.png");
                    g_object_unref(w);
                    break;
                }
                if (w) g_object_unref(w);
            }
            g_application_quit(G_APPLICATION(app));
            return G_SOURCE_REMOVE;
        }
        default:
            g_application_quit(G_APPLICATION(app));
            return G_SOURCE_REMOVE;
    }

    g_capture_step++;
    return G_SOURCE_CONTINUE;
}

static void on_app_activate(GtkApplication *app, gpointer user_data) {
    (void)user_data;
    sp_theme_load();
    sp_app_state_init(&g_app_state);
    GtkWidget *win = sp_main_window_create(app, &g_app_state);
    gtk_window_present(GTK_WINDOW(win));

    if (g_capture_dir) {
        gtk_stack_set_transition_duration(g_app_state.stack, 0);
        g_capture_step = 0;
        g_timeout_add(350, on_capture_timer, app);
    }
}

static void on_app_shutdown(GtkApplication *app, gpointer user_data) {
    (void)app;
    (void)user_data;
    sp_app_state_free(&g_app_state);
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--capture-dir") == 0 && i + 1 < argc) {
            g_capture_dir = argv[i + 1];
            /* Remove custom flags before passing to GtkApplication */
            for (int j = i; j + 2 < argc; ++j) {
                argv[j] = argv[j + 2];
            }
            argc -= 2;
            break;
        }
    }

    GtkApplication *app = gtk_application_new("edu.algorithms.SmartPortfolio",
                                              G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_app_activate), NULL);
    g_signal_connect(app, "shutdown", G_CALLBACK(on_app_shutdown), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
