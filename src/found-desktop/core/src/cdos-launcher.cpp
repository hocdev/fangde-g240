#include <gtk/gtk.h>
#include <libintl.h>
#include <clocale>
#include <cstring>
#include <vector>

static bool confirm_restart()
{
    if (!gtk_init_check(nullptr, nullptr))
        return false;

    GtkWidget *dialog = gtk_message_dialog_new(nullptr, GTK_DIALOG_MODAL,
        GTK_MESSAGE_WARNING, GTK_BUTTONS_YES_NO, "%s",
        gettext("Do you want to restart Cinnamon?"));
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s",
        gettext("Cinnamon just crashed. You are currently running in Fallback Mode."));
    gtk_window_set_keep_above(GTK_WINDOW(dialog), TRUE);
    const int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    return response == GTK_RESPONSE_YES;
}

static void start_fallback()
{
    if (g_file_test("/usr/bin/gnome-panel", G_FILE_TEST_IS_EXECUTABLE))
        g_spawn_command_line_async("gnome-panel --replace", nullptr);
    else if (g_file_test("/usr/bin/tint2", G_FILE_TEST_IS_EXECUTABLE))
    {
        g_spawn_command_line_sync("killall tint2", nullptr, nullptr, nullptr, nullptr);
        g_spawn_command_line_async("tint2", nullptr);
    }
    g_spawn_command_line_async("metacity --replace", nullptr);
}

int main(int argc, char **argv)
{
    std::setlocale(LC_ALL, "");
    bindtextdomain("cdos-desktop", "/usr/share/found-desktop/locale");
    textdomain("cdos-desktop");

    char executable[] = "cdos-desktop";
    char replace[] = "--replace";
    std::vector<char *> args{executable, replace};
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], replace) != 0)
            args.push_back(argv[i]);
    args.push_back(nullptr);

    do
    {
        int status = 0;
        g_autoptr(GError) error = nullptr;
        if (g_spawn_sync(nullptr, args.data(), nullptr, G_SPAWN_SEARCH_PATH,
                         nullptr, nullptr, nullptr, nullptr, &status, &error))
        {
            if (status == 0)
                return 0;
        }
        else
            g_warning("cdos-desktop: %s", error->message);
        start_fallback();
    } while (confirm_restart());
    return 0;
}
