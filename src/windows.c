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

#include <gdk/gdkx.h>
#include <X11/extensions/Xrandr.h>

static bool mapping = false;

#define PLACE_ON_FIXED 0
#define PLACE_ON_PRIMARY 0
#define PLACE_ON_ACTIVE 1
#define PLACE_ON_MOUSE 2
#define PLACE_ON_ALL 3

static void enable_stuff(void);

static void populate_monitors(GtkComboBoxText *combo)
{
    gtk_combo_box_text_remove_all(combo);

    Display *dpy = gdk_x11_get_default_xdisplay();
    Window root_win = GDK_ROOT_WINDOW();
    int ev_base = 0, err_base = 0;
    int major = 0, minor = 0;

    if (dpy &&
        XRRQueryExtension(dpy, &ev_base, &err_base) &&
        XRRQueryVersion(dpy, &major, &minor) &&
        (major > 1 || (major == 1 && minor >= 5)))
    {
        int n = 0;
        XRRMonitorInfo *monitors = XRRGetMonitors(dpy, root_win, True, &n);
        if (monitors) {
            for (int i = 0; i < n; ++i) {
                char *name = XGetAtomName(dpy, monitors[i].name);
                if (name) {
                    gtk_combo_box_text_append(combo, name, name);
                    XFree(name);
                }
            }
            XRRFreeMonitors(monitors);
        }
    }
}

void windows_setup_tab(void)
{
    GtkWidget *w;
    gchar *s;

    mapping = true;

    w = get_widget("focus_new");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 tree_get_bool("focus/focusNew", TRUE));

    w = get_widget("place_mouse");
    s = tree_get_string("placement/policy", "Smart");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 !g_ascii_strcasecmp(s, "UnderMouse"));
    g_free(s);

    w = get_widget("place_active_popup");
    s = tree_get_string("placement/monitor", "Any");
    if (!g_ascii_strcasecmp(s, "Active"))
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_ACTIVE);
    else if (!g_ascii_strcasecmp(s, "Mouse"))
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_MOUSE);
    else if (!g_ascii_strcasecmp(s, "Primary"))
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_PRIMARY);
    else
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_ALL);
    g_free(s);

    GtkWidget *fixed_w = get_widget("fixed_monitor");
    populate_monitors(GTK_COMBO_BOX_TEXT(fixed_w));

    w = get_widget("primary_monitor_popup");
    s = tree_get_string("placement/primaryMonitor", "");
    if (!g_ascii_strcasecmp(s, "Active")) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_ACTIVE);
        gtk_entry_set_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(fixed_w))), "1");
    } else if (!g_ascii_strcasecmp(s, "Mouse")) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_MOUSE);
        gtk_entry_set_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(fixed_w))), "1");
    } else {
        const gchar *val = (s && *s) ? s : "1";
        gtk_combo_box_set_active(GTK_COMBO_BOX(w), PLACE_ON_FIXED);
        if (!gtk_combo_box_set_active_id(GTK_COMBO_BOX(fixed_w), val))
            gtk_entry_set_text(GTK_ENTRY(gtk_bin_get_child(GTK_BIN(fixed_w))), val);
    }
    g_free(s);

    enable_stuff();

    mapping = false;
}

static void enable_stuff(void)
{
    GtkWidget *w;
    gboolean b;

    w = get_widget("primary_monitor_popup");
    b = gtk_combo_box_get_active(GTK_COMBO_BOX(w)) == PLACE_ON_FIXED;
    w = get_widget("fixed_monitor");
    gtk_widget_set_sensitive(w, b);
}

void on_primary_monitor_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    switch (gtk_combo_box_get_active(w)) {
    case 0:
      {
        GtkWidget *w2 = get_widget("fixed_monitor");
        g_autofree gchar *text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(w2));
        tree_set_string("placement/primaryMonitor", (text && *text) ? text : "1");
        break;
      }
    case 1:
      tree_set_string("placement/primaryMonitor", "Active");
      break;
    case 2:
      tree_set_string("placement/primaryMonitor", "Mouse");
      break;
    }
    enable_stuff();
}

void on_fixed_monitor_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    g_autofree gchar *text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(w));
    if (text && *text)
        tree_set_string("placement/primaryMonitor", text);
}

void on_focus_new_toggled(GtkToggleButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_bool("focus/focusNew", gtk_toggle_button_get_active(w));
}

void on_place_mouse_toggled(GtkToggleButton *w, gpointer data)
{
    if (mapping) return;

    tree_set_string("placement/policy",
                    (gtk_toggle_button_get_active(w) ?
                     "UnderMouse" : "Smart"));
    enable_stuff();
}

void on_place_active_popup_changed(GtkComboBox *w, gpointer data)
{
    if (mapping) return;

    switch (gtk_combo_box_get_active(w)) {
    case 0:
      tree_set_string("placement/monitor", "Primary");
      break;
    case 1:
      tree_set_string("placement/monitor", "Active");
      break;
    case 2:
      tree_set_string("placement/monitor", "Mouse");
      break;
    case 3:
      tree_set_string("placement/monitor", "Any");
      break;
    }
}
