#include "gtk4-layer-shell.h"
#include <gtk/gtk.h>

static void activate(GtkApplication* app, void* _data) {
    (void)_data;

    // Create the GTK window
    GtkWindow* gtk_window = GTK_WINDOW(gtk_application_window_new(app));
    gtk_layer_init_for_window(gtk_window);
    gtk_layer_set_layer(gtk_window, GTK_LAYER_SHELL_LAYER_TOP);
    gtk_layer_auto_exclusive_zone_enable(gtk_window);
    gtk_window_set_default_size(gtk_window, 400, 400);

	GtkWidget *pic = gtk_picture_new_for_filename("/home/schnei/wallpapers/11729.jpg");
	gtk_picture_set_content_fit(GTK_PICTURE(pic), GTK_CONTENT_FIT_FILL); // or COVER/CONTAIN
	gtk_widget_set_opacity(pic, 0.1);
	gtk_window_set_child(gtk_window, pic);

    // Present the window
    gtk_window_present(gtk_window);
}

int main(int argc, char **argv) {
    GtkApplication* app = gtk_application_new("com.github.wmww.gtk4-layer-shell.example", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
