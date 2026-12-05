#include "archive.h"
#include "theme.h"
#include "main.h"

#include <gio/gio.h>
#include <glib/gi18n.h>
#include <errno.h>
#include <string.h>

#define gtk_msg(type, ...)                                                  \
    do {                                                                    \
        GtkWidget *msgw = gtk_message_dialog_new(                           \
            GTK_WINDOW(mainwin),                                            \
            GTK_DIALOG_DESTROY_WITH_PARENT | GTK_DIALOG_MODAL,              \
            (type),                                                         \
            GTK_BUTTONS_OK,                                                 \
            __VA_ARGS__);                                                   \
        gtk_dialog_run(GTK_DIALOG(msgw));                                   \
        gtk_widget_destroy(msgw);                                           \
    } while (false)

static gchar *get_theme_dir(void);
static gchar *name_from_dir(const gchar *dir);
static gchar *install_theme_to(const gchar *file, const gchar *to);
static bool create_theme_archive(const gchar *dir, const gchar *name,
                                 const gchar *to);

gchar *archive_install(const gchar *path)
{
    g_autofree gchar *dest = get_theme_dir();
    if (!dest)
        return nullptr;

    gchar *name = install_theme_to(path, dest);
    if (name)
        gtk_msg(GTK_MESSAGE_INFO, _("\"%s\" was installed to %s"), name, dest);

    return name;
}

void archive_create(const gchar *path)
{
    g_autofree gchar *name = name_from_dir(path);
    if (!name)
        return;

    g_autofree gchar *cwd = g_get_current_dir();
    g_autofree gchar *file = g_strdup_printf("%s.obt", name);
    g_autofree gchar *dest = g_build_filename(cwd, file, nullptr);

    if (create_theme_archive(path, name, dest))
        gtk_msg(GTK_MESSAGE_INFO, _("\"%s\" was successfully created"), dest);
}

static bool create_theme_archive(const gchar *dir, const gchar *name,
                                 const gchar *to)
{
    g_autofree gchar *glob = g_strdup_printf("%s/openbox-3/", name);
    g_autofree gchar *parentdir = g_build_filename(dir, "..", nullptr);
    g_autoptr(GError) err = nullptr;
    g_autofree gchar *errtxt = nullptr;

    const char *const argv[] = {
        "tar", "-c", "-z", "-f", to, "-C", parentdir, glob, nullptr
    };

    g_autoptr(GSubprocess) proc = g_subprocess_newv(
        argv, G_SUBPROCESS_FLAGS_STDERR_PIPE, &err);
    if (!proc) {
        gtk_msg(GTK_MESSAGE_ERROR, _("Unable to run the \"tar\" command: %s"),
                err->message);
        return false;
    }

    if (!g_subprocess_communicate_utf8(proc, nullptr, nullptr,
                                       nullptr, &errtxt, &err)) {
        gtk_msg(GTK_MESSAGE_ERROR, _("Unable to run the \"tar\" command: %s"),
                err->message);
        return false;
    }

    if (!g_subprocess_get_successful(proc)) {
        gtk_msg(GTK_MESSAGE_ERROR,
                _("Unable to create the theme archive \"%s\".\n"
                  "The following errors were reported:\n%s"),
                to, errtxt ? errtxt : "");
        return false;
    }

    return true;
}

static gchar *get_theme_dir(void)
{
    gchar *dir = g_build_filename(g_get_home_dir(), ".themes", nullptr);
    if (g_mkdir_with_parents(dir, 0755) == -1) {
        gtk_msg(GTK_MESSAGE_ERROR,
                _("Unable to create directory \"%s\": %s"),
                dir, g_strerror(errno));
        g_free(dir);
        return nullptr;
    }
    return dir;
}

static gchar *name_from_dir(const gchar *dir)
{
    g_autofree gchar *rc = g_build_filename(dir, "openbox-3", "themerc", nullptr);

    if (!g_file_test(rc, G_FILE_TEST_IS_REGULAR)) {
        gtk_msg(GTK_MESSAGE_ERROR,
                _("\"%s\" does not appear to be a valid Openbox theme directory"),
                dir);
        return nullptr;
    }
    return g_path_get_basename(dir);
}

static gchar *install_theme_to(const gchar *file, const gchar *to)
{
    g_autoptr(GError) err = nullptr;
    g_autofree gchar *outtxt = nullptr;
    g_autofree gchar *errtxt = nullptr;

    const char *const argv[] = {
        "tar", "-x", "-v", "-z",
#ifdef __linux__
        /* Assume GNU tar on Linux. */
        "--wildcards",
#endif
        "-f", file, "-C", to, "*/openbox-3/", nullptr
    };

    g_autoptr(GSubprocess) proc = g_subprocess_newv(
        argv, G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_PIPE,
        &err);
    if (!proc) {
        gtk_msg(GTK_MESSAGE_ERROR, _("Unable to run the \"tar\" command: %s"),
                err->message);
        return nullptr;
    }

    if (!g_subprocess_communicate_utf8(proc, nullptr, nullptr,
                                       &outtxt, &errtxt, &err)) {
        gtk_msg(GTK_MESSAGE_ERROR, _("Unable to run the \"tar\" command: %s"),
                err->message);
        return nullptr;
    }

    if (!g_subprocess_get_successful(proc)) {
        gtk_msg(GTK_MESSAGE_ERROR,
                _("Unable to extract the file \"%s\".\n"
                  "Please ensure that \"%s\" is writable and that the file is "
                  "a valid Openbox theme archive.\n"
                  "The following errors were reported:\n%s"),
                file, to, errtxt ? errtxt : "");
        return nullptr;
    }

    gchar *name = nullptr;
    g_auto(GStrv) lines = g_strsplit(outtxt ? outtxt : "", "\n", 0);
    for (gchar **it = lines; *it; ++it) {
        gchar *marker = strstr(*it, "/openbox-3/");
        if (marker && strcmp(marker, "/openbox-3/") == 0) {
            *marker = '\0';
            name = g_strdup(*it);
            break;
        }
    }

    return name;
}
