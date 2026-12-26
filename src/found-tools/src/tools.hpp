#pragma once
#include <gtk/gtk.h>
#include <libintl.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <unistd.h>
#include <sys/wait.h>
namespace fs = std::filesystem;
using std::string;
using Strings = std::vector<string>;
using Action = std::function<void()>;
#define _(x) gettext(x)

inline void init(int &argc, char **&argv)
{
    gtk_init(&argc, &argv);
    bindtextdomain("found-tools", "/usr/share/locale");
    textdomain("found-tools");
}

struct UI {
    GtkBuilder *builder = gtk_builder_new();
    explicit UI(const char *path) {
        gtk_builder_set_translation_domain(builder, "found-tools");
        g_autoptr(GError) error = nullptr;
        if (!gtk_builder_add_from_file(builder, path, &error))
            throw std::runtime_error(error->message);
    }
    ~UI() { g_object_unref(builder); }
    GtkWidget *operator[](const char *name) const {
        auto *obj = gtk_builder_get_object(builder, name);
        if (!obj) throw std::runtime_error(string("Missing UI object: ") + name);
        return GTK_WIDGET(obj);
    }
};

// For GTK signals without extra arguments (clicked, changed, toggled, destroy).
inline void on(gpointer obj, const char *signal, Action fn)
{
    g_signal_connect_data(obj, signal, G_CALLBACK(+[](gpointer, gpointer p) {
        auto action = *static_cast<Action *>(p);
        action();
    }), new Action(std::move(fn)), [](gpointer p, GClosure *) {
        delete static_cast<Action *>(p);
    }, G_CONNECT_DEFAULT);
}

inline void show(GtkWidget *window, Action after_show = {})
{
    on(window, "destroy", [] { gtk_main_quit(); });
    gtk_widget_show_all(window);
    if (after_show) after_show();
    gtk_main();
}

// Caller owns the returned pixbuf. Preserve aspect ratio for all previews.
inline GdkPixbuf *load_preview(const char *path, int width, int height = 0)
{
    if (!path || !*path) return nullptr;
    return gdk_pixbuf_new_from_file_at_scale(path, width, height ? height : width, TRUE, nullptr);
}

inline bool message(GtkWindow *parent, const string &text, bool ask = false)
{
    auto dlg = gtk_message_dialog_new(parent, GTK_DIALOG_MODAL,
        ask ? GTK_MESSAGE_QUESTION : GTK_MESSAGE_ERROR,
        ask ? GTK_BUTTONS_YES_NO : GTK_BUTTONS_CLOSE, "%s", text.c_str());
    int answer = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    return answer == GTK_RESPONSE_YES;
}

inline string file_dialog(GtkWindow *parent, const char *title, bool images = false,
                          GtkFileChooserAction action = GTK_FILE_CHOOSER_ACTION_OPEN)
{
    auto w = gtk_file_chooser_dialog_new(title, parent, action, _("Cancel"), GTK_RESPONSE_CANCEL,
                                          _("Open"), GTK_RESPONSE_ACCEPT, nullptr);
    auto chooser = GTK_FILE_CHOOSER(w);
    if (images) {
        auto filter = gtk_file_filter_new();
        gtk_file_filter_add_pixbuf_formats(filter);
        gtk_file_filter_set_name(filter, _("Images"));
        gtk_file_chooser_add_filter(chooser, filter);
        auto preview = gtk_image_new();
        gtk_file_chooser_set_preview_widget(chooser, preview);
        on(chooser, "update-preview", [=] {
            g_autofree char *path = gtk_file_chooser_get_preview_filename(chooser);
            g_autoptr(GdkPixbuf) pic = load_preview(path, 180);
            gtk_image_set_from_pixbuf(GTK_IMAGE(preview), pic);
            gtk_file_chooser_set_preview_widget_active(chooser, pic != nullptr);
        });
    }
    string result;
    if (gtk_dialog_run(GTK_DIALOG(w)) == GTK_RESPONSE_ACCEPT) {
        g_autofree char *path = gtk_file_chooser_get_filename(chooser);
        if (path) result = path;
    }
    gtk_widget_destroy(w);
    return result;
}

inline std::vector<char *> pointers(const Strings &values)
{
    std::vector<char *> args;
    for (auto &value : values) args.push_back(const_cast<char *>(value.c_str()));
    args.push_back(nullptr);
    return args;
}

inline bool run(const Strings &args, string *output = nullptr)
{
    int status = 0;
    g_autofree char *out = nullptr;
    g_autoptr(GError) error = nullptr;
    if (!g_spawn_sync(nullptr, pointers(args).data(), nullptr, G_SPAWN_SEARCH_PATH,
                      nullptr, nullptr, output ? &out : nullptr, nullptr, &status, &error)) {
        g_printerr("%s\n", error->message);
        return false;
    }
    if (output && out) *output = out;
    return status == 0;
}

inline void style(const char *file)
{
    g_autoptr(GtkCssProvider) provider = gtk_css_provider_new();
    if (gtk_css_provider_load_from_path(provider, file, nullptr))
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
            GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
}

inline string read_file(const fs::path &path)
{
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
inline bool save_file(const fs::path &path, const string &text)
{
    if (!path.parent_path().empty() && g_mkdir_with_parents(path.parent_path().c_str(), 0755))
        return false;
    return g_file_set_contents(path.c_str(), text.data(), text.size(), nullptr);
}
inline void pack(GtkWidget *box, GtkWidget *child, bool expand = false)
{
    gtk_box_pack_start(GTK_BOX(box), child, expand, expand, 0);
}
inline GtkWidget *button(const char *text, Action action)
{
    auto w = gtk_button_new_with_label(text);
    on(w, "clicked", std::move(action));
    return w;
}
