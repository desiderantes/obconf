#include "main.h"

void on_about_clicked()
{
    gtk_window_present(GTK_WINDOW(get_widget("about_window")));
}

void on_about_response(GtkDialog *dialog, gint response_id)
{
    gtk_widget_hide(GTK_WIDGET(dialog));
}

gboolean on_about_window_delete_event()
{
    gtk_widget_hide(get_widget("about_window"));
    return TRUE;
}
