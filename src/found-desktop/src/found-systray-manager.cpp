#include <gtk/gtk.h>
#include <json-glib/json-glib.h>
#include <libintl.h>
#include <algorithm>
#include <string>
#include <vector>

namespace {
constexpr auto schema_id = "org.cdos";
constexpr auto grouped_key = "grouped-applets";

bool has_power_supply()
{
    g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, nullptr);
    if (!bus)
        return false;

    g_autoptr(GVariant) reply = g_dbus_connection_call_sync(bus, "org.freedesktop.UPower",
        "/org/freedesktop/UPower/devices/DisplayDevice", "org.freedesktop.DBus.Properties",
        "Get", g_variant_new("(ss)", "org.freedesktop.UPower.Device", "PowerSupply"),
        G_VARIANT_TYPE("(v)"), G_DBUS_CALL_FLAGS_NONE, 1000, nullptr, nullptr);
    if (!reply)
        return false;

    g_autoptr(GVariant) value = nullptr;
    g_variant_get(reply, "(v)", &value);
    return g_variant_is_of_type(value, G_VARIANT_TYPE_BOOLEAN) && g_variant_get_boolean(value);
}

std::string applet_name(const std::string &id)
{
    if (id.empty() || id.find('/') != std::string::npos || id == "." || id == "..")
        return {};
    const std::string roots[] = {
        std::string(g_get_home_dir()) + "/.local/share/found/applets/",
        "/usr/share/found-desktop/applets/"
    };
    for (const auto &root : roots)
    {
        const auto path = root + id + "/metadata.json";
        g_autoptr(JsonParser) parser = json_parser_new();
        if (!json_parser_load_from_file(parser, path.c_str(), nullptr))
            continue;
        JsonNode *node = json_parser_get_root(parser);
        if (!node || !JSON_NODE_HOLDS_OBJECT(node))
            continue;
        JsonNode *name = json_object_get_member(json_node_get_object(node), "name");
        if (name && json_node_get_value_type(name) == G_TYPE_STRING)
        {
            const char *text = json_node_get_string(name);
            if (text && *text)
                return gettext(text);
        }
        return id;
    }
    return {};
}

void selection_changed(GtkComboBox *combo, GSettings *settings)
{
    const char *id = gtk_widget_get_name(GTK_WIDGET(combo));
    const char *choice = gtk_combo_box_get_active_id(combo);
    if (!choice)
        return;

    g_auto(GStrv) current = g_settings_get_strv(settings, grouped_key);
    std::vector<const char *> next;
    for (char **p = current; *p; ++p)
    {
        if (g_str_equal(*p, id) && g_str_equal(choice, "panel"))
            continue;
        if (std::none_of(next.begin(), next.end(),
                         [p](const char *s) { return g_str_equal(s, *p); }))
            next.push_back(*p);
    }
    if (g_str_equal(choice, "group") && !g_strv_contains(current, id))
        next.push_back(id);
    next.push_back(nullptr);
    g_settings_set_strv(settings, grouped_key, next.data());
}

struct Manager {
    GSettings *settings;
    GtkWidget *list;
    bool power;
    bool feedback_key;

    void load()
    {
        static const std::string excluded[] = {
            "show-desktop@cdos.org", "systray@cdos.org", "menu@cdos.org", "scale@cdos.org",
            "window-list@cdos.org", "calendar@cdos.org", "grouped-applets@cdos.org",
            "removable-drives@cdos.org", "power-menu@cdos.org"
        };
        gtk_container_foreach(GTK_CONTAINER(list), [](GtkWidget *w, gpointer) {
            gtk_widget_destroy(w);
        }, nullptr);
        g_auto(GStrv) enabled = g_settings_get_strv(settings, "enabled-applets");
        g_auto(GStrv) grouped = g_settings_get_strv(settings, grouped_key);
        const bool feedback = feedback_key && g_settings_get_boolean(settings, "enable-feedback");
        for (char **p = enabled; *p; ++p)
        {
            g_auto(GStrv) parts = g_strsplit(*p, ":", 4);
            if (g_strv_length(parts) < 3)
                continue;
            const std::string id = parts[2];
            if (std::find(std::begin(excluded), std::end(excluded), id) != std::end(excluded)
                || (!feedback && id == "feedback@cdos.org"))
                continue;
            const auto name = applet_name(id);
            if (name.empty())
                continue;

            GtkWidget *row = gtk_list_box_row_new();
            GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
            GtkWidget *label = gtk_label_new(name.c_str());
            GtkWidget *combo = gtk_combo_box_text_new();
            gtk_style_context_add_class(gtk_widget_get_style_context(row), "traygroup-listbox-item");
            gtk_style_context_add_class(gtk_widget_get_style_context(label), "traygroup-listbox-item-label");
            gtk_style_context_add_class(gtk_widget_get_style_context(combo), "traygroup-listbox-item-select");
            gtk_widget_set_size_request(row, 480, 50);
            gtk_widget_set_size_request(combo, 140, 30);
            gtk_widget_set_margin_end(combo, 10);
            gtk_widget_set_name(combo, id.c_str());
            gtk_container_add(GTK_CONTAINER(row), box);
            gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 5);
            gtk_box_pack_end(GTK_BOX(box), combo, FALSE, FALSE, 0);

            const bool in_group = g_strv_contains(grouped, id.c_str());
            if (in_group || g_str_equal(parts[0], "right"))
            {
                gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "panel", gettext("On Panel"));
                gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "group", gettext("In Group"));
                gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), in_group ? "group" : "panel");
            }
            if (!power && id == "power@cdos.org")
                gtk_widget_set_sensitive(combo, FALSE);
            g_signal_connect(combo, "changed", G_CALLBACK(selection_changed), settings);
            gtk_list_box_insert(GTK_LIST_BOX(list), row, -1);
        }
        gtk_widget_show_all(list);
    }
};

void reload(GSettings *, const char *, Manager *manager)
{
    manager->load();
}
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    bindtextdomain("found-desktop", "/usr/share/locale");
    textdomain("found-desktop");

    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    if (gtk_css_provider_load_from_path(css, "/usr/share/found-systray-manager/style.css", nullptr))
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
            GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_USER);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), gettext("Systray Settings"));
    gtk_window_set_icon_name(GTK_WINDOW(window), "preferences-system");
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_widget_set_size_request(window, 480, 480);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);

    GtkWidget *body = gtk_scrolled_window_new(nullptr, nullptr);
    GtkWidget *list = gtk_list_box_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(body), "traygroup-box");
    gtk_style_context_add_class(gtk_widget_get_style_context(list), "traygroup-listbox");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(body), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list), GTK_SELECTION_NONE);
    gtk_container_add(GTK_CONTAINER(body), list);
    gtk_container_add(GTK_CONTAINER(window), body);

    g_autoptr(GSettingsSchema) schema = g_settings_schema_source_lookup(
        g_settings_schema_source_get_default(), schema_id, TRUE);
    if (!schema)
        return 1;
    g_autoptr(GSettings) settings = g_settings_new_full(schema, nullptr, nullptr);
    Manager manager{settings, list, has_power_supply(),
                    !!g_settings_schema_has_key(schema, "enable-feedback")};
    g_signal_connect(settings, "changed::enabled-applets", G_CALLBACK(reload), &manager);
    if (manager.feedback_key)
        g_signal_connect(settings, "changed::enable-feedback", G_CALLBACK(reload), &manager);
    manager.load();
    gtk_widget_show_all(window);
    gtk_main();
    g_signal_handlers_disconnect_by_data(settings, &manager);
    return 0;
}
