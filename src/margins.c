/* -*- indent-tabs-mode: nil; tab-width: 4; c-basic-offset: 4; -*-

   margins.c for ObConf, the configuration tool for Openbox
   Copyright (c) 2003-2007   Dana Jansens
   Copyright (c) 2003        Tim Riley

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   See the COPYING file for a copy of the GNU General Public License.
*/

#include "main.h"
#include "tree.h"

static bool mapping = false;

void margins_setup_tab(void)
{
    GtkWidget *w;

    mapping = true;

    {
        const char *const icon_names[] = {
            "video-display",
            "preferences-desktop-display",
            "obconf-video-display",
            nullptr
        };
        g_autoptr(GIcon) icon = g_themed_icon_new_from_names(
            (char **)icon_names, -1);
        gtk_image_set_from_gicon(GTK_IMAGE(get_widget("image3")),
                                 icon, GTK_ICON_SIZE_DIALOG);
    }

    w = get_widget("margins_left");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("margins/left", 0));

    w = get_widget("margins_right");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("margins/right", 0));

    w = get_widget("margins_top");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("margins/top", 0));

    w = get_widget("margins_bottom");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("margins/bottom", 0));

    mapping = false;
}

void on_margins_left_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("margins/left", gtk_spin_button_get_value_as_int(w));
}

void on_margins_right_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("margins/right", gtk_spin_button_get_value_as_int(w));
}

void on_margins_top_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("margins/top", gtk_spin_button_get_value_as_int(w));
}

void on_margins_bottom_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("margins/bottom", gtk_spin_button_get_value_as_int(w));
}

