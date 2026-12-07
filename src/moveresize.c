/* -*- indent-tabs-mode: nil; tab-width: 4; c-basic-offset: 4; -*-

   windows.c for ObConf, the configuration tool for Openbox
   Copyright (c) 2003-2008   Dana Jansens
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

#define POPUP_NONPIXEL 0
#define POPUP_ALWAYS   1
#define POPUP_NEVER    2

#define POSITION_CENTER 0
#define POSITION_TOP    1
#define POSITION_FIXED  2

#define EDGE_CENTER 0
#define EDGE_LEFT   1
#define EDGE_RIGHT  2

static void enable_stuff();
static void write_fixed_position(const gchar *coord);

void moveresize_setup_tab(void)
{
    GtkWidget *w;
    gchar *s;
    gint pos, i;
    gboolean opp;

    mapping = true;

    w = get_widget("resize_contents");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 tree_get_bool("resize/drawContents", TRUE));

    w = get_widget("resist_window");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("resistance/strength", 10));

    w = get_widget("resist_edge");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("resistance/screen_edge_strength",
                                           20));

    {
        g_autofree gchar *pb = tree_get_string("resistance/pointer_barriers", "no");
        char *end = nullptr;
        long val = strtol(pb, &end, 10);
        gint len = 0;

        if (end && end != pb && *end == '\0' && val > 0)
            len = (gint)val;
        else if (!g_ascii_strcasecmp(pb, "yes") ||
                 !g_ascii_strcasecmp(pb, "true") ||
                 !g_ascii_strcasecmp(pb, "on"))
            len = 48;

        w = get_widget("pointer_barriers");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w), len > 0);

        w = get_widget("pointer_barriers_size");
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), len > 0 ? len : 48);
    }

    w = get_widget("resize_popup");
    s = tree_get_string("resize/popupShow", "NonPixel");
    if (!g_ascii_strcasecmp(s, "Always"))     pos = POPUP_ALWAYS;
    else if (!g_ascii_strcasecmp(s, "Never")) pos = POPUP_NEVER;
    else                              pos = POPUP_NONPIXEL;
    g_free(s);
    gtk_combo_box_set_active(GTK_COMBO_BOX(w), pos);

    w = get_widget("drag_threshold");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w),
                              tree_get_int("mouse/dragThreshold", 8));

    w = get_widget("resize_position");
    s = tree_get_string("resize/popupPosition", "Center");
    if (!g_ascii_strcasecmp(s, "Top"))   pos = POSITION_TOP;
    if (!g_ascii_strcasecmp(s, "Fixed")) pos = POSITION_FIXED;
    else                         pos = POSITION_CENTER;
    g_free(s);
    gtk_combo_box_set_active(GTK_COMBO_BOX(w), pos);

    w = get_widget("fixed_x_popup");
    s = tree_get_string("resize/popupFixedPosition/x", "0");
    opp = s[0] == '-';
    if (s[0] == '-' || s[0] == '+') ++s;
    if (!g_ascii_strcasecmp(s, "Center")) pos = EDGE_CENTER;
    else if (opp) pos = EDGE_RIGHT;
    else pos = EDGE_LEFT;
    gtk_combo_box_set_active(GTK_COMBO_BOX(w), pos);

    w = get_widget("fixed_x_pos");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), MAX(atoi(s), 0));
    g_free(s);

    w = get_widget("fixed_y_popup");
    s = tree_get_string("resize/popupFixedPosition/y", "0");
    opp = s[0] == '-';
    if (!g_ascii_strcasecmp(s, "Center")) pos = EDGE_CENTER;
    else if (opp) pos = EDGE_RIGHT;
    else pos = EDGE_LEFT;
    gtk_combo_box_set_active(GTK_COMBO_BOX(w), pos);

    w = get_widget("fixed_y_pos");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), MAX(atoi(s), 0));
    g_free(s);

    i = tree_get_int("mouse/screenEdgeWarpTime", 400);

    w = get_widget("warp_edge");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w), i != 0);

    w = get_widget("warp_edge_time");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), i ? i : 400);

    enable_stuff();

    mapping = false;
}

static void enable_stuff()
{
    GtkWidget *w;
    gboolean b;

    w = get_widget("resize_popup");
    b = gtk_combo_box_get_active(GTK_COMBO_BOX(w)) != POPUP_NEVER;
    w = get_widget("resize_position");
    gtk_widget_set_sensitive(w, b);

    w = get_widget("pointer_barriers");
    b = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));
    gtk_widget_set_sensitive(get_widget("pointer_barriers_size"), b);
    gtk_widget_set_sensitive(get_widget("pointer_barriers_units"), b);

    w = get_widget("warp_edge");
    b = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));
    w = get_widget("warp_edge_time");
    gtk_widget_set_sensitive(w, b);

    w = get_widget("resize_position");
    b = gtk_combo_box_get_active(GTK_COMBO_BOX(w)) == POSITION_FIXED;
    w = get_widget("fixed_x_popup");
    gtk_widget_set_sensitive(w, b);
    w = get_widget("fixed_y_popup");
    gtk_widget_set_sensitive(w, b);
    if (!b) {
        w = get_widget("fixed_x_pos");
        gtk_widget_set_sensitive(w, FALSE);
        w = get_widget("fixed_y_pos");
        gtk_widget_set_sensitive(w, FALSE);
    }
    else {
        w = get_widget("fixed_x_popup");
        b = gtk_combo_box_get_active(GTK_COMBO_BOX(w)) != EDGE_CENTER;
        w = get_widget("fixed_x_pos");
        gtk_widget_set_sensitive(w, b);

        w = get_widget("fixed_y_popup");
        b = gtk_combo_box_get_active(GTK_COMBO_BOX(w)) != EDGE_CENTER;
        w = get_widget("fixed_y_pos");
        gtk_widget_set_sensitive(w, b);
    }
}

void on_resist_window_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("resistance/strength", gtk_spin_button_get_value_as_int(w));
}

void on_resist_edge_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("resistance/screen_edge_strength",
                 gtk_spin_button_get_value_as_int(w));
}

void on_resize_contents_toggled(GtkToggleButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_bool("resize/drawContents", gtk_toggle_button_get_active(w));
}

void on_resize_popup_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    switch(gtk_combo_box_get_active(w)) {
    case 0:
      tree_set_string("resize/popupShow", "NonPixel");
      break;
    case 1:
      tree_set_string("resize/popupShow", "Always");
      break;
    case 2:
      tree_set_string("resize/popupShow", "Never");
      break;
    }
    enable_stuff();
}

void on_drag_threshold_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("mouse/dragThreshold",
                 gtk_spin_button_get_value_as_int(w));
}

void on_resize_position_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    switch(gtk_combo_box_get_active(w)) {
    case 0:
      tree_set_string("resize/popupPosition", "Center");
      break;
    case 1:
      tree_set_string("resize/popupPosition", "Top");
      break;
    case 2:
      tree_set_string("resize/popupPosition", "Fixed");
      break;
    }
    enable_stuff();
}

static void write_fixed_position(const gchar *coord)
{
    GtkWidget *popup;
    gchar *popupname;
    gchar *val;
    gchar *valname;
    gint edge;

    g_assert(!strcmp(coord, "x") || !strcmp(coord, "y"));

    popupname = g_strdup_printf("fixed_%s_popup", coord);
    popup = get_widget(popupname);
    g_free(popupname);

    edge = gtk_combo_box_get_active(GTK_COMBO_BOX(popup));
    g_assert(edge == EDGE_CENTER || edge == EDGE_LEFT || edge == EDGE_RIGHT);

    if (edge == EDGE_CENTER)
        val = g_strdup("center");
    else {
        GtkWidget *spin;
        gchar *spinname;
        gint i;

        spinname = g_strdup_printf("fixed_%s_pos", coord);
        spin = get_widget(spinname);
        g_free(spinname);

        i = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin));

        if (edge == EDGE_LEFT)
            val = g_strdup_printf("%d", i);
        else
            val = g_strdup_printf("-%d", i);
    }

    valname = g_strdup_printf("resize/popupFixedPosition/%s", coord);
    tree_set_string(valname, val);
    g_free(valname);
    g_free(val);
}


void on_fixed_x_position_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    write_fixed_position("x");
    enable_stuff();
}

void on_fixed_y_position_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    write_fixed_position("y");
    enable_stuff();
}

void on_fixed_x_pos_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    write_fixed_position("x");
}

void on_fixed_y_pos_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    write_fixed_position("y");
}

void on_warp_edge_toggled(GtkToggleButton *w, gpointer data)
{
    if (mapping) return;

    if (gtk_toggle_button_get_active(w)) {
        GtkWidget *w2;

        w2 = get_widget("warp_edge_time");
        tree_set_int("mouse/screenEdgeWarpTime",
                     gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w2)));
    }
    else
        tree_set_int("mouse/screenEdgeWarpTime", 0);
    enable_stuff();
}

void on_warp_edge_time_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("mouse/screenEdgeWarpTime",
                 gtk_spin_button_get_value_as_int(w));
}

void on_pointer_barriers_toggled(GtkToggleButton *w, gpointer data)
{
    if (mapping) return;

    if (gtk_toggle_button_get_active(w)) {
        GtkWidget *w2 = get_widget("pointer_barriers_size");
        tree_set_int("resistance/pointer_barriers",
                     gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w2)));
    } else {
        tree_set_string("resistance/pointer_barriers", "no");
    }
    enable_stuff();
}

void on_pointer_barriers_size_value_changed(GtkSpinButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_int("resistance/pointer_barriers",
                 gtk_spin_button_get_value_as_int(w));
}

