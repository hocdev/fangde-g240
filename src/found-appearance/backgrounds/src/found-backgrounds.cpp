#include <gio/gio.h>
#include <string>

static bool builtin(const std::string &theme)
{
    return theme == "Found" || theme == "FoundDark";
}

static void sync_theme(GSettings *interface, const char *, GSettings *background)
{
    g_autofree char *theme = g_settings_get_string(interface, "gtk-theme");
    if (!builtin(theme)) return;
    g_autofree char *icons = g_settings_get_string(interface, "icon-theme");
    if (builtin(icons) && !g_str_equal(theme, icons) && g_settings_is_writable(interface, "icon-theme"))
        g_settings_set_string(interface, "icon-theme", theme);

    const std::string dir = "/usr/share/backgrounds/found/";
    const auto light = dir + "default.svg", dark = dir + "Starry_01.svg";
    const auto &file = g_str_equal(theme, "Found") ? light : dark;
    if (!g_file_test(file.c_str(), G_FILE_TEST_IS_REGULAR)) return;
    g_autofree char *uri = g_settings_get_string(background, "picture-uri");
    const std::string current = g_str_has_prefix(uri, "file://") ? uri + 7 : uri;
    if ((current == light || current == dark) && "file://" + file != uri &&
        g_settings_is_writable(background, "picture-uri"))
        g_settings_set_string(background, "picture-uri", ("file://" + file).c_str());
}

int main()
{
    g_autoptr(GSettings) interface = g_settings_new("org.cdos.desktop.interface");
    g_autoptr(GSettings) background = g_settings_new("org.cdos.desktop.background");
    g_signal_connect(interface, "changed::gtk-theme", G_CALLBACK(sync_theme), background);
    sync_theme(interface, nullptr, background);
    g_autoptr(GMainLoop) loop = g_main_loop_new(nullptr, FALSE);
    g_main_loop_run(loop);
}
