/* -*- indent-tabs-mode: nil; tab-width: 4; c-basic-offset: 4; -*-

   main.c for ObConf, the configuration tool for Openbox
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
#include "callbacks.h"
#include "archive.h"
#include "theme.h"
#include "appearance.h"
#include "windows.h"
#include "margins.h"
#include "mouse.h"
#include "desktops.h"
#include "dock.h"
#include "preview_update.h"
#include "moveresize.h"

#include <glib/gi18n.h>
#include <gdk/gdkx.h>
#include <stdlib.h>

GtkWidget *mainwin = nullptr;
GtkWidget *tabstrip = nullptr;

GtkBuilder *builder = nullptr;
xmlDocPtr doc = nullptr;
xmlNodePtr root = nullptr;
RrInstance *rrinst = nullptr;
gchar *obc_config_file = nullptr;
gint obc_tab = 0;
ObtPaths *paths = nullptr;
ObtXmlInst *parse_i = nullptr;

static GtkApplication *obc_app = nullptr;
static gchar *obc_theme_install = nullptr;
static gchar *obc_theme_archive = nullptr;
static bool obc_initialized = false;

void obconf_error(gchar *msg, gboolean modal)
{
    GtkWidget *d = gtk_message_dialog_new(
        mainwin ? GTK_WINDOW(mainwin) : nullptr,
        GTK_DIALOG_DESTROY_WITH_PARENT | (modal ? GTK_DIALOG_MODAL : 0),
        GTK_MESSAGE_ERROR,
        GTK_BUTTONS_CLOSE,
        "%s", msg);
    gtk_window_set_title(GTK_WINDOW(d), _("ObConf Error"));
    if (!mainwin && obc_app)
        gtk_application_add_window(obc_app, GTK_WINDOW(d));
    g_signal_connect(d, "response", G_CALLBACK(gtk_widget_destroy), nullptr);
    gtk_widget_show(d);
}

static void print_version(void)
{
    g_print("ObConf %s\n", PACKAGE_VERSION);
    g_print(_("Copyright (c)"));
    g_print(" 2003-2008   Dana Jansens\n");
    g_print(_("Copyright (c)"));
    g_print(" 2003        Tim Riley\n");
    g_print(_("Copyright (c)"));
    g_print(" 2007        Javeed Shaikh\n\n");
    g_print("This program comes with ABSOLUTELY NO WARRANTY.\n");
    g_print("This is free software, and you are welcome to redistribute it\n");
    g_print("under certain conditions. See the file COPYING for details.\n\n");
}

static bool get_all(Window win, Atom prop, Atom type, gint size,
                    guchar **data, guint *num)
{
    bool ret = false;
    guchar *xdata = nullptr;
    Atom ret_type;
    gint ret_size;
    gulong ret_items, bytes_left;

    gint res = XGetWindowProperty(gdk_x11_get_default_xdisplay(), win, prop,
                                  0l, G_MAXLONG, FALSE, type, &ret_type,
                                  &ret_size, &ret_items, &bytes_left, &xdata);
    if (res == Success) {
        if (ret_size == size && ret_items > 0) {
            *data = g_malloc(ret_items * (size / 8));
            for (guint i = 0; i < ret_items; ++i) {
                switch (size) {
                case 8:
                    (*data)[i] = xdata[i];
                    break;
                case 16:
                    ((guint16 *)*data)[i] = ((gushort *)xdata)[i];
                    break;
                case 32:
                    ((guint32 *)*data)[i] = ((gulong *)xdata)[i];
                    break;
                default:
                    g_assert_not_reached();
                }
            }
            *num = (guint)ret_items;
            ret = true;
        }
        XFree(xdata);
    }
    return ret;
}

static bool prop_get_string_utf8(Window win, Atom prop, gchar **ret)
{
    gchar *raw;
    guint num;

    if (get_all(win, prop,
                gdk_x11_get_xatom_by_name("UTF8_STRING"),
                8, (guchar **)&raw, &num))
    {
        gchar *str = g_strndup(raw, num);
        g_free(raw);
        if (g_utf8_validate(str, -1, nullptr)) {
            *ret = str;
            return true;
        }
        g_free(str);
    }
    return false;
}

static gint on_handle_local_options(GApplication *app,
                                    GVariantDict *options,
                                    gpointer user_data)
{
    if (g_variant_dict_contains(options, "version")) {
        print_version();
        return 0;
    }

    const gchar *opt_str = nullptr;
    if (g_variant_dict_lookup(options, "archive", "^&ay", &opt_str)) {
        g_free(obc_theme_archive);
        obc_theme_archive = g_strdup(opt_str);
        archive_create(obc_theme_archive);
        return 0;
    }

    if (g_variant_dict_lookup(options, "install", "^&ay", &opt_str)) {
        g_free(obc_theme_install);
        obc_theme_install = g_strdup(opt_str);
    }

    if (g_variant_dict_lookup(options, "config-file", "^&ay", &opt_str)) {
        g_free(obc_config_file);
        obc_config_file = g_strdup(opt_str);
    }

    gint tab = 0;
    if (g_variant_dict_lookup(options, "tab", "i", &tab)) {
        obc_tab = MAX(tab - 1, 0);
    }

    return -1; /* continue normal activation */
}

static void on_activate(GApplication *app, gpointer user_data)
{
    if (obc_initialized) {
        if (mainwin)
            gtk_window_present(GTK_WINDOW(mainwin));
        return;
    }
    obc_initialized = true;

    gtk_icon_theme_add_resource_path(gtk_icon_theme_get_default(),
                                     "/org/openbox/obconf/icons");

    g_autoptr(GError) error = nullptr;
    builder = gtk_builder_new();
    register_builder_callbacks(builder);
    gtk_builder_add_from_resource(builder, "/org/openbox/obconf/obconf.ui", &error);

    if (error) {
        obconf_error(_("Failed to load the obconf.ui interface file. You have probably failed to install ObConf properly."), TRUE);
        g_printerr("%s\n", error->message);
        return;
    }

    paths = obt_paths_new();
    parse_i = obt_xml_instance_new();
    rrinst = rr_instance_new(gdk_x11_get_default_xdisplay(), gdk_x11_get_default_screen());

    if (!obc_config_file) {
        g_autofree gchar *p = nullptr;
        if (prop_get_string_utf8(GDK_ROOT_WINDOW(),
                                 gdk_x11_get_xatom_by_name("_OB_CONFIG_FILE"),
                                 &p))
        {
            obc_config_file = g_filename_from_utf8(p, -1, nullptr, nullptr, nullptr);
        }
    }

    if (!((obc_config_file &&
           obt_xml_load_file(parse_i, obc_config_file, "openbox_config")) ||
          obt_xml_load_config_file(parse_i, "openbox", "rc.xml",
                                   "openbox_config")))
    {
        obconf_error(_("Failed to load an rc.xml. You have probably failed to install Openbox properly."), TRUE);
        return;
    }

    doc = obt_xml_doc(parse_i);
    root = obt_xml_root(parse_i);

    const xmlError *e = xmlGetLastError();
    if (e) {
        g_autofree gchar *a = g_strdup_printf(
            _("Error while parsing the Openbox configuration file.  Your configuration file is not valid XML.\n\nMessage: %s"),
            e->message);
        obconf_error(a, TRUE);
        return;
    }

    gtk_builder_connect_signals(builder, nullptr);

    GtkAboutDialog *about = GTK_ABOUT_DIALOG(
        gtk_builder_get_object(builder, "about_window"));
    g_autoptr(GdkPixbuf) icon = gdk_pixbuf_new_from_resource_at_scale(
        "/org/openbox/obconf/obconf.svg", 64, 64, TRUE, nullptr);

    gtk_about_dialog_set_version(about, PACKAGE_VERSION);
    if (icon) {
        gtk_window_set_default_icon(icon);
        gtk_about_dialog_set_logo(about, icon);
    }

    theme_setup_tab();
    appearance_setup_tab();
    windows_setup_tab();
    moveresize_setup_tab();
    mouse_setup_tab();
    desktops_setup_tab();
    margins_setup_tab();
    dock_setup_tab();

    mainwin = get_widget("main_window");
    tabstrip = get_widget("tabstrip");
    gtk_application_add_window(GTK_APPLICATION(app), GTK_WINDOW(mainwin));

    if (obc_theme_install)
        theme_install(obc_theme_install);
    else
        theme_load_all();

    /* the main window is shown in obconf_show_main() once theme previews complete */
}

static void on_open(GApplication *app,
                    GFile **files,
                    gint n_files,
                    const gchar *hint,
                    gpointer user_data)
{
    if (n_files > 0 && !obc_theme_install) {
        obc_theme_install = g_file_get_path(files[0]);
    }
    on_activate(app, user_data);
}

static void on_shutdown(GApplication *app, gpointer user_data)
{
    preview_update_set_active_font(nullptr);
    preview_update_set_inactive_font(nullptr);
    preview_update_set_menu_header_font(nullptr);
    preview_update_set_menu_item_font(nullptr);
    preview_update_set_osd_active_font(nullptr);
    preview_update_set_osd_inactive_font(nullptr);
    preview_update_set_title_layout(nullptr);

    g_clear_pointer(&rrinst, rr_instance_free);
    g_clear_pointer(&parse_i, obt_xml_instance_unref);
    g_clear_pointer(&paths, obt_paths_unref);
    g_clear_object(&builder);
    g_clear_pointer(&obc_config_file, g_free);
    g_clear_pointer(&obc_theme_install, g_free);
    g_clear_pointer(&obc_theme_archive, g_free);
}

gboolean on_main_window_delete_event(GtkWidget *w, GdkEvent *e, gpointer d)
{
    if (obc_app)
        g_application_quit(G_APPLICATION(obc_app));
    return FALSE;
}

void on_close_clicked(void)
{
    if (obc_app)
        g_application_quit(G_APPLICATION(obc_app));
}

void obconf_show_main(void)
{
    if (gtk_widget_get_visible(mainwin))
        return;

    gtk_widget_show(mainwin);

    if (obc_tab) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(tabstrip));
        GtkWidget *page = g_list_nth_data(children, obc_tab);
        if (page)
            gtk_stack_set_visible_child(GTK_STACK(tabstrip), page);
        g_list_free(children);
    }
}

int main(int argc, char **argv)
{
#ifdef ENABLE_NLS
    bindtextdomain(PACKAGE_NAME, LOCALEDIR);
    bind_textdomain_codeset(PACKAGE_NAME, "UTF-8");
    textdomain(PACKAGE_NAME);
#endif

    static const GOptionEntry entries[] = {
        { "version", 0, G_OPTION_FLAG_NONE, G_OPTION_ARG_NONE, nullptr,
          N_("Display the version and exit"), nullptr },
        { "install", 0, G_OPTION_FLAG_NONE, G_OPTION_ARG_FILENAME, nullptr,
          N_("Install the given theme archive and select it"), N_("ARCHIVE.obt") },
        { "archive", 0, G_OPTION_FLAG_NONE, G_OPTION_ARG_FILENAME, nullptr,
          N_("Create a theme archive from the given theme directory"), N_("THEME") },
        { "config-file", 0, G_OPTION_FLAG_NONE, G_OPTION_ARG_FILENAME, nullptr,
          N_("Specify the path to the config file to use"), N_("FILE") },
        { "tab", 0, G_OPTION_FLAG_NONE, G_OPTION_ARG_INT, nullptr,
          N_("Switch to tab number NUMBER on startup"), N_("NUMBER") },
        G_OPTION_ENTRY_NULL
    };

    obc_app = gtk_application_new("org.openbox.obconf",
                                  G_APPLICATION_HANDLES_OPEN |
                                  G_APPLICATION_NON_UNIQUE);
    g_application_add_main_option_entries(G_APPLICATION(obc_app), entries);
    g_application_set_option_context_parameter_string(G_APPLICATION(obc_app),
                                                      _("[ARCHIVE.obt]"));
    g_application_set_option_context_description(
        G_APPLICATION(obc_app),
        _("Please report bugs at " PACKAGE_BUGREPORT));

    g_signal_connect(obc_app, "handle-local-options",
                     G_CALLBACK(on_handle_local_options), nullptr);
    g_signal_connect(obc_app, "activate",
                     G_CALLBACK(on_activate), nullptr);
    g_signal_connect(obc_app, "open",
                     G_CALLBACK(on_open), nullptr);
    g_signal_connect(obc_app, "shutdown",
                     G_CALLBACK(on_shutdown), nullptr);

    int status = g_application_run(G_APPLICATION(obc_app), argc, argv);
    g_clear_object(&obc_app);
    return status;
}
