// Based on the Found locale tool, Copyright 2016-2018 CPU and Fundamental
// Software Research Center, CAS; 1997-2003 The XFree86 Project, Inc.
#include "tools.hpp"

int main(int argc, char **argv)
{
    if (geteuid() != 0) {
        execl("/usr/bin/pkexec", "pkexec", "/usr/bin/found-locale", nullptr);
        return 1;
    }
    init(argc, argv);
    UI ui("/usr/share/found-locale/window.ui");
    auto window = GTK_WINDOW(ui["main_window"]);
    gtk_window_set_title(window, _("Language Support"));
    gtk_label_set_text(GTK_LABEL(ui["lang_label"]), _("Language for menus and windows:"));
    gtk_label_set_text(GTK_LABEL(ui["lang_tip"]), _("Changes take effect next time you reboot."));
    gtk_label_set_text(GTK_LABEL(ui["apply_label"]), _("Use the same language chioces for startup and the login screen."));
    gtk_label_set_text(GTK_LABEL(ui["apply_tip"]), _("Will change some format, like numeric, time, monetary, telephone, and more."));
    gtk_button_set_label(GTK_BUTTON(ui["apply_button"]), _("Apply System-Wide"));
    const char *file = "/etc/default/locale";
    string lang = g_getenv("LANG") ? g_getenv("LANG") : "";
    std::ifstream config(file);
    for (string line; std::getline(config, line);) {
        if (line.rfind("LANG=", 0) != 0) continue;
        auto pos = line.find_first_not_of(" \"'", 5);
        if (pos != string::npos) lang = line.substr(pos);
        break;
    }
    auto combo = GTK_COMBO_BOX(ui["lang_combo"]);
    g_autoptr(GtkListStore) model = gtk_list_store_new(1, G_TYPE_STRING);
    for (auto name : {_("English"), _("Vietnamese")}) {
        GtkTreeIter it;
        gtk_list_store_insert_with_values(model, &it, -1, 0, name, -1);
    }
    gtk_combo_box_set_model(combo, GTK_TREE_MODEL(model));
    auto text = gtk_cell_renderer_text_new();
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(combo), text, TRUE);
    gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(combo), text, "text", 0);
    gtk_combo_box_set_active(combo, lang.rfind("vi", 0) == 0);
    on(ui["apply_button"], "clicked", [=] {
        string country = gtk_combo_box_get_active(combo) == 1 ? "vi_VN" : "en_US";
        string encoding = country + ".UTF-8";
        string data = "LANG=" + encoding + "\nLANGUAGE=" + country + ":" + country.substr(0,2) + "\n";
        for (string key : {"CTYPE","NUMERIC","TIME","COLLATE","MONETARY","MESSAGES","PAPER",
                           "NAME","ADDRESS","TELEPHONE","MEASUREMENT","IDENTIFICATION"})
            data += "LC_" + key + "=" + encoding + "\n";
        if (!save_file(file, data + "LC_ALL=\n"))
            message(window, _("Change language configuration failed!"));
        else if (message(window, _("Changes will effets on next reboot, reboot now?"), true))
            run({"/usr/sbin/reboot"});
    });
    show(GTK_WIDGET(window));
    return 0;
}
