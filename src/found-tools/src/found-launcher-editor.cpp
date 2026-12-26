#include "tools.hpp"
#include <gio/gdesktopappinfo.h>
#include <getopt.h>
#include <sys/stat.h>

static constexpr auto group = G_KEY_FILE_DESKTOP_GROUP;

static bool valid_command(const char *line)
{
    g_auto(GStrv) args = nullptr;
    if (!g_shell_parse_argv(line,nullptr,&args,nullptr)) return false;
    g_autofree char *exe = g_find_program_in_path(args[0]);
    return exe != nullptr;
}

int main(int argc,char **argv)
{
    init(argc,argv);
    option options[] = {{"original",1,nullptr,'o'},{"directory",1,nullptr,'d'},
                        {"file",1,nullptr,'f'},{"mode",1,nullptr,'m'},{}};
    fs::path source, dest;
    string mode, id;
    int c;
    while ((c=getopt_long(argc,argv,"o:d:f:m:",options,nullptr))!=-1) {
        switch(c) {
        case 'o': source = optarg; break;
        case 'd': dest = optarg; break;
        case 'f': id = fs::path(optarg).filename(); break;
        case 'm': mode = optarg; break;
        default: return 2;
        }
    }
    bool directory = mode=="directory", panel = mode=="panel-launcher";
    const auto panel_dir = fs::path(g_get_user_data_dir())/"cdos/panel-launchers";
    if (!id.empty()) {
        if (fs::is_regular_file(panel_dir/id)) source = panel_dir/id;
        else if (auto info = g_desktop_app_info_new(id.c_str())) {
            if (auto file = g_desktop_app_info_get_filename(info)) source = file;
            g_object_unref(info);
        } else source = fs::path(g_get_home_dir())/".cdos/panel-launchers"/id;
    }
    if (!panel && !(mode=="nemo-launcher" && !dest.empty()) &&
        !((directory || mode=="launcher") && !source.empty())) return 2;
    UI ui(directory ? "/usr/share/found-launcher-editor/directory-editor.ui"
                    : "/usr/share/found-launcher-editor/launcher-editor.ui");
    auto dialog = GTK_DIALOG(ui["editor"]);
    auto window = GTK_WINDOW(dialog);
    g_autoptr(GKeyFile) key = g_key_file_new();
    if (!source.empty() && fs::exists(source) &&
        !g_key_file_load_from_file(key,source.c_str(),
            GKeyFileFlags(G_KEY_FILE_KEEP_COMMENTS|G_KEY_FILE_KEEP_TRANSLATIONS),nullptr)) {
        message(window,_("Cannot read desktop file.")); return 1;
    }
    auto load = [&](const char *field,const char *control) {
        g_autofree char *value = g_key_file_get_string(key,group,field,nullptr);
        if (value) gtk_entry_set_text(GTK_ENTRY(ui[control]),value);
    };
    load("Name","name-entry");
    load("Comment","comment-entry");
    auto name = GTK_ENTRY(ui["name-entry"]);
    auto comment = GTK_ENTRY(ui["comment-entry"]);
    auto exec = directory ? nullptr : GTK_ENTRY(ui["exec-entry"]);
    auto terminal = directory ? nullptr : GTK_TOGGLE_BUTTON(ui["terminal-check"]);
    gtk_entry_set_max_length(name,255);
    if (exec) {
        load("Exec","exec-entry");
        gtk_toggle_button_set_active(terminal,g_key_file_get_boolean(key,group,"Terminal",nullptr));
        on(ui["exec-browse"],"clicked",[=] {
            auto path = file_dialog(window,_("Choose an executable"));
            if (!path.empty()) {
                g_autofree char *quoted = g_shell_quote(path.c_str());
                gtk_entry_set_text(exec,quoted);
            }
        });
    }
    g_autofree char *old_icon = g_key_file_get_string(key,group,"Icon",nullptr);
    string icon = old_icon ? old_icon : directory ? "folder" : "application-x-executable";
    auto render = [&] {
        auto image = GTK_IMAGE(ui["icon-image"]);
        if (g_path_is_absolute(icon.c_str())) {
            g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_file_at_scale(icon.c_str(),48,48,TRUE,nullptr);
            gtk_image_set_from_pixbuf(image,pix);
        } else gtk_image_set_from_icon_name(image,icon.c_str(),GTK_ICON_SIZE_DIALOG);
    };
    render();
    on(ui["icon-button"],"clicked",[&] {
        auto path = file_dialog(window,_("Select an icon"),true);
        if (!path.empty()) { icon=path; render(); }
    });
    auto validate = [&] {
        g_autofree char *label = g_strdup(gtk_entry_get_text(name));
        bool valid = *g_strstrip(label) && (!exec || valid_command(gtk_entry_get_text(exec)));
        gtk_dialog_set_response_sensitive(dialog,GTK_RESPONSE_OK,valid);
        if (exec) gtk_entry_set_icon_from_icon_name(exec,GTK_ENTRY_ICON_SECONDARY,
            valid_command(gtk_entry_get_text(exec)) ? "emblem-ok-symbolic" : "dialog-warning-symbolic");
    };
    on(name,"changed",validate);
    if (exec) on(exec,"changed",validate);
    validate();
    gtk_widget_show_all(GTK_WIDGET(dialog));
    int result = 1;
    while (gtk_dialog_run(dialog)==GTK_RESPONSE_OK) {
        string title = gtk_entry_get_text(name);
        if (gtk_entry_get_text_length(comment) > (panel || directory ? 255 : 32)) {
            message(window,_("Comment is too long."));
            continue;
        }
        fs::path target = source;
        Strings launchers;
        g_autoptr(GSettings) settings = panel ? g_settings_new("org.cdos") : nullptr;
        if (panel) {
            g_auto(GStrv) ids = g_settings_get_strv(settings,"panel-launchers");
            for (char **p=ids;*p;++p) launchers.emplace_back(*p);
            auto match = std::find(launchers.begin(),launchers.end(),id);
            if (match==launchers.end() && launchers.size()>=8) {
                message(window,_("The maximum number of quick launch panel for 8")); continue;
            }
            if (!id.empty()) target = panel_dir/id;
            else for (int i=0;;++i) {
                target = panel_dir/("cdos-custom-launcher-"+std::to_string(i)+".desktop");
                if (!fs::exists(target)) break;
            }
            if (match==launchers.end()) launchers.emplace_back(target.filename());
            else *match = target.filename();
        } else if (!dest.empty()) {
            if (title.find('/')!=string::npos) { message(window,_("Invalid file name")); continue; }
            target = dest/(title+".desktop");
            if (fs::exists(target) && target!=source) { message(window,_("File already exists.")); continue; }
        } else if (source.is_absolute() && source.string().rfind("/usr/",0)==0)
            target = fs::path(g_get_user_data_dir())/(directory?"desktop-directories":"applications")/source.filename();
        g_key_file_set_string(key,group,"Type",directory?"Directory":"Application");
        g_key_file_set_string(key,group,"Name",title.c_str());
        g_key_file_set_string(key,group,"Comment",gtk_entry_get_text(comment));
        g_key_file_set_string(key,group,"Icon",icon.c_str());
        if (exec) {
            g_key_file_set_string(key,group,"Exec",gtk_entry_get_text(exec));
            g_key_file_set_boolean(key,group,"Terminal",gtk_toggle_button_get_active(terminal));
        }
        g_autofree char *content = g_key_file_to_data(key,nullptr,nullptr);
        if (!save_file(target,content)) {
            auto desktop = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP);
            if (!panel && !directory && desktop && dest!=desktop &&
                message(window,_("Cannot create the launcher at this location.  Add to the desktop instead?"),true))
                dest = desktop;
            else message(window,_("Cannot save launcher."));
            continue;
        }
        if (!dest.empty()) chmod(target.c_str(),0755);
        if (panel) {
            std::vector<const char *> values;
            for (auto &s:launchers) values.push_back(s.c_str());
            values.push_back(nullptr);
            g_settings_set_strv(settings,"panel-launchers",values.data());
            g_settings_sync();
        }
        result = 0;
        break;
    }
    gtk_widget_destroy(GTK_WIDGET(dialog));
    return result;
}
