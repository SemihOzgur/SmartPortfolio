#ifndef SMARTPORTFOLIO_UI_VIEWS_H
#define SMARTPORTFOLIO_UI_VIEWS_H

#include "ui/app_state.h"
#include <gtk/gtk.h>

GtkWidget *sp_dashboard_view_create(AppState *state);
void       sp_dashboard_view_refresh(AppState *state);

GtkWidget *sp_portfolio_view_create(AppState *state);
void       sp_portfolio_view_refresh(AppState *state);

GtkWidget *sp_profit_view_create(AppState *state);
void       sp_profit_view_refresh(AppState *state);

GtkWidget *sp_sorting_view_create(AppState *state);
void       sp_sorting_view_refresh(AppState *state);

GtkWidget *sp_benchmark_view_create(AppState *state);
void       sp_benchmark_view_refresh(AppState *state);

GtkWidget *sp_data_view_create(AppState *state);
void       sp_data_view_refresh(AppState *state);

GtkWidget *sp_guide_view_create(AppState *state);

GtkWidget *sp_main_window_create(GtkApplication *app, AppState *state);

#endif /* SMARTPORTFOLIO_UI_VIEWS_H */
