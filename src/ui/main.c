#include "ui/app_state.h"
#include "ui/theme.h"
#include "ui/views.h"
#include <gtk/gtk.h>

static AppState g_app_state;

static void on_app_activate(GtkApplication *app, gpointer user_data) {
    (void)user_data;
    sp_theme_load();
    sp_app_state_init(&g_app_state);
    GtkWidget *win = sp_main_window_create(app, &g_app_state);
    gtk_window_present(GTK_WINDOW(win));
}

static void on_app_shutdown(GtkApplication *app, gpointer user_data) {
    (void)app;
    (void)user_data;
    sp_app_state_free(&g_app_state);
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("edu.algorithms.SmartPortfolio",
                                              G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_app_activate), NULL);
    g_signal_connect(app, "shutdown", G_CALLBACK(on_app_shutdown), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
