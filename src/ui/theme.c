#include "ui/theme.h"
#include <stdio.h>

void sp_theme_load(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *candidates[] = {
        SP_SOURCE_DIR "/assets/styles/dark_terminal.css",
        "assets/styles/dark_terminal.css",
        "../assets/styles/dark_terminal.css"
    };

    gboolean loaded = FALSE;
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        if (g_file_test(candidates[i], G_FILE_TEST_EXISTS)) {
            gtk_css_provider_load_from_path(provider, candidates[i]);
            loaded = TRUE;
            break;
        }
    }

    if (!loaded) {
        const char *fallback_css =
            "window { background-color: #10141C; color: #F8FAFC; }"
            ".sp-card { background-color: #1A2230; border: 1px solid #263244; border-radius: 10px; padding: 14px; }";
        gtk_css_provider_load_from_string(provider, fallback_css);
    }

    GdkDisplay *display = gdk_display_get_default();
    if (display) {
        gtk_style_context_add_provider_for_display(
            display,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }

    GtkSettings *settings = gtk_settings_get_default();
    if (settings) {
        g_object_set(settings, "gtk-application-prefer-dark-theme", TRUE, NULL);
    }

    g_object_unref(provider);
}
