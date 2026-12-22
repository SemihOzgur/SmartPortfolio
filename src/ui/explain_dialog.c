#include "ui/explain_dialog.h"
#include "ui/charts.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AlgoId       algo_id;
    AlgoTracer   tracer_copy;
    bool         has_trace;
    size_t       step_idx;
    guint        timer_id;
    GtkWidget   *drawing_area;
    GtkWidget   *step_label;
    GtkWidget   *play_btn;
} ExplainDialogCtx;

static void explain_draw(GtkDrawingArea *area, cairo_t *cr, int w, int h, gpointer ud) {
    (void)area;
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    const AlgoGuideEntry *e = sp_algo_catalog_get(ctx->algo_id);
    sp_chart_draw_trace_step(cr, w, h, &ctx->tracer_copy, ctx->step_idx, e ? e->name : "Adimlar");
}

static void update_step_ui(ExplainDialogCtx *ctx) {
    if (!ctx->has_trace) return;
    char buf[64];
    snprintf(buf, sizeof(buf), "Adim: %zu / %zu", ctx->step_idx + 1, ctx->tracer_copy.count);
    gtk_label_set_text(GTK_LABEL(ctx->step_label), buf);
    gtk_widget_queue_draw(ctx->drawing_area);
}

static gboolean on_anim_tick(gpointer ud) {
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    if (!ctx->has_trace || ctx->tracer_copy.count == 0) {
        ctx->timer_id = 0;
        return G_SOURCE_REMOVE;
    }
    if (ctx->step_idx + 1 < ctx->tracer_copy.count) {
        ctx->step_idx++;
        update_step_ui(ctx);
        return G_SOURCE_CONTINUE;
    }
    ctx->timer_id = 0;
    gtk_button_set_label(GTK_BUTTON(ctx->play_btn), "Oynat");
    return G_SOURCE_REMOVE;
}

static void on_prev_clicked(GtkButton *btn, gpointer ud) {
    (void)btn;
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    if (ctx->step_idx > 0) {
        ctx->step_idx--;
        update_step_ui(ctx);
    }
}

static void on_next_clicked(GtkButton *btn, gpointer ud) {
    (void)btn;
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    if (ctx->has_trace && ctx->step_idx + 1 < ctx->tracer_copy.count) {
        ctx->step_idx++;
        update_step_ui(ctx);
    }
}

static void on_play_clicked(GtkButton *btn, gpointer ud) {
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    if (!ctx->has_trace || ctx->tracer_copy.count == 0) return;
    if (ctx->timer_id != 0) {
        g_source_remove(ctx->timer_id);
        ctx->timer_id = 0;
        gtk_button_set_label(btn, "Oynat");
    } else {
        if (ctx->step_idx + 1 >= ctx->tracer_copy.count) {
            ctx->step_idx = 0;
        }
        ctx->timer_id = g_timeout_add(380, on_anim_tick, ctx);
        gtk_button_set_label(btn, "Duraklat");
    }
}

static void on_dialog_destroy(GtkWidget *w, gpointer ud) {
    (void)w;
    ExplainDialogCtx *ctx = (ExplainDialogCtx *)ud;
    if (ctx->timer_id != 0) {
        g_source_remove(ctx->timer_id);
        ctx->timer_id = 0;
    }
    sp_tracer_free(&ctx->tracer_copy);
    free(ctx);
}

static GtkWidget *make_section_card(const char *title, const char *body, bool mono) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(card, "sp-card");

    GtkWidget *lbl_t = gtk_label_new(title);
    gtk_label_set_xalign(GTK_LABEL(lbl_t), 0.0f);
    gtk_widget_add_css_class(lbl_t, "sp-section-title");
    gtk_box_append(GTK_BOX(card), lbl_t);

    GtkWidget *lbl_b = gtk_label_new(body ? body : "-");
    gtk_label_set_xalign(GTK_LABEL(lbl_b), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(lbl_b), TRUE);
    gtk_label_set_selectable(GTK_LABEL(lbl_b), TRUE);
    if (mono) {
        gtk_widget_add_css_class(lbl_b, "sp-mono");
    }
    gtk_box_append(GTK_BOX(card), lbl_b);
    return card;
}

void sp_show_explain_dialog(GtkWindow *parent,
                            AlgoId algo_id,
                            const AlgoTracer *optional_tracer,
                            const char *live_result_summary) {
    const AlgoGuideEntry *entry = sp_algo_catalog_get(algo_id);
    if (!entry) return;

    ExplainDialogCtx *ctx = (ExplainDialogCtx *)calloc(1, sizeof(ExplainDialogCtx));
    if (!ctx) return;
    ctx->algo_id = algo_id;

    if (optional_tracer && optional_tracer->count > 0) {
        if (sp_tracer_init(&ctx->tracer_copy, optional_tracer->count)) {
            for (size_t i = 0; i < optional_tracer->count; ++i) {
                const AlgoStep *s = &optional_tracer->steps[i];
                sp_tracer_push(&ctx->tracer_copy, s->type, s->a, s->b, s->c,
                               s->v1, s->v2, s->v3, s->flag, "%s", s->note);
            }
            ctx->has_trace = true;
        }
    }

    GtkWidget *win = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(win), entry->name);
    gtk_window_set_default_size(GTK_WINDOW(win), 860, 720);
    if (parent) {
        gtk_window_set_transient_for(GTK_WINDOW(win), parent);
    }
    g_signal_connect(win, "destroy", G_CALLBACK(on_dialog_destroy), ctx);

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_window_set_child(GTK_WINDOW(win), scroll);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(root, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), root);

    /* Header */
    GtkWidget *title = gtk_label_new(entry->name);
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(root), title);

    GtkWidget *badges = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    char b1[96], b2[96], b3[128];
    snprintf(b1, sizeof(b1), "Yaklasim: %s", entry->paradigm);
    snprintf(b2, sizeof(b2), "Zaman: %s", entry->time_complexity);
    snprintf(b3, sizeof(b3), "Bellek: %s", entry->space_complexity);

    GtkWidget *l1 = gtk_label_new(b1); gtk_widget_add_css_class(l1, "sp-badge-blue");
    GtkWidget *l2 = gtk_label_new(b2); gtk_widget_add_css_class(l2, "sp-badge-green");
    GtkWidget *l3 = gtk_label_new(b3); gtk_widget_add_css_class(l3, "sp-badge-amber");
    gtk_box_append(GTK_BOX(badges), l1);
    gtk_box_append(GTK_BOX(badges), l2);
    gtk_box_append(GTK_BOX(badges), l3);
    gtk_box_append(GTK_BOX(root), badges);

    if (live_result_summary && *live_result_summary) {
        gtk_box_append(GTK_BOX(root), make_section_card("Gercek Calistirma Sonucu", live_result_summary, false));
    }

    gtk_box_append(GTK_BOX(root), make_section_card("Calisma Mantigi & Teorik Aciklama", entry->explanation, false));
    gtk_box_append(GTK_BOX(root), make_section_card("Pseudocode (Gercek C Implementasyonu ile Birebir)", entry->pseudocode, true));
    gtk_box_append(GTK_BOX(root), make_section_card("Adim Adim Ornek", entry->step_example, false));

    /* Live Step Animation Panel if trace exists */
    if (ctx->has_trace) {
        GtkWidget *anim_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        gtk_widget_add_css_class(anim_card, "sp-card-accent");

        GtkWidget *atitle = gtk_label_new("Gercek Adim Animasyonu (C Cekirdek Kaydi)");
        gtk_label_set_xalign(GTK_LABEL(atitle), 0.0f);
        gtk_widget_add_css_class(atitle, "sp-section-title");
        gtk_box_append(GTK_BOX(anim_card), atitle);

        ctx->drawing_area = gtk_drawing_area_new();
        gtk_widget_set_size_request(ctx->drawing_area, -1, 250);
        gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->drawing_area), explain_draw, ctx, NULL);
        gtk_box_append(GTK_BOX(anim_card), ctx->drawing_area);

        GtkWidget *ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget *btn_prev = gtk_button_new_with_label("< Onceki");
        ctx->play_btn = gtk_button_new_with_label("Oynat");
        GtkWidget *btn_next = gtk_button_new_with_label("Sonraki >");
        gtk_widget_add_css_class(btn_prev, "sp-btn-secondary");
        gtk_widget_add_css_class(ctx->play_btn, "sp-btn-primary");
        gtk_widget_add_css_class(btn_next, "sp-btn-secondary");

        ctx->step_label = gtk_label_new("");
        gtk_widget_set_hexpand(ctx->step_label, TRUE);
        gtk_label_set_xalign(GTK_LABEL(ctx->step_label), 1.0f);

        g_signal_connect(btn_prev, "clicked", G_CALLBACK(on_prev_clicked), ctx);
        g_signal_connect(ctx->play_btn, "clicked", G_CALLBACK(on_play_clicked), ctx);
        g_signal_connect(btn_next, "clicked", G_CALLBACK(on_next_clicked), ctx);

        gtk_box_append(GTK_BOX(ctrl), btn_prev);
        gtk_box_append(GTK_BOX(ctrl), ctx->play_btn);
        gtk_box_append(GTK_BOX(ctrl), btn_next);
        gtk_box_append(GTK_BOX(ctrl), ctx->step_label);
        gtk_box_append(GTK_BOX(anim_card), ctrl);
        gtk_box_append(GTK_BOX(root), anim_card);
        update_step_ui(ctx);
    }

    GtkWidget *pros_cons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(pros_cons), TRUE);
    gtk_box_append(GTK_BOX(pros_cons), make_section_card("Avantajlar", entry->advantages, false));
    gtk_box_append(GTK_BOX(pros_cons), make_section_card("Dezavantajlar", entry->disadvantages, false));
    gtk_box_append(GTK_BOX(root), pros_cons);

    gtk_box_append(GTK_BOX(root), make_section_card("Hangi Durumlarda Tercih Edilmeli?", entry->when_to_use, false));

    gtk_window_present(GTK_WINDOW(win));
}
