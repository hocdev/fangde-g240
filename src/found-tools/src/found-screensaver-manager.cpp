#include "tools.hpp"
#include <libxml/parser.h>
#include <set>

using Document = std::unique_ptr<xmlDoc,decltype(&xmlFreeDoc)>;
static Document parse(const fs::path &file)
{
    return {xmlReadFile(file.c_str(),nullptr,XML_PARSE_NONET|XML_PARSE_NOERROR|XML_PARSE_NOWARNING),xmlFreeDoc};
}
static string field(xmlNode *parent,const char *tag)
{
    for (auto n=parent?parent->children:nullptr;n;n=n->next) {
        if (!xmlStrEqual(n->name,BAD_CAST tag)) continue;
        auto value=xmlNodeGetContent(n);
        string result=value?reinterpret_cast<char *>(value):"";
        xmlFree(value);
        return result;
    }
    return {};
}
static string picture(GSettings *settings)
{
    g_autofree char *path=g_settings_get_string(settings,"picture-uri");
    if (g_str_has_prefix(path,"file://")) {
        g_autofree char *file=g_filename_from_uri(path,nullptr,nullptr);
        if (file) return file;
    }
    return path;
}
static string first_image(const fs::path &path)
{
    std::error_code ec;
    if (fs::is_directory(path,ec)) {
        for (auto &f:fs::directory_iterator(path,ec))
            if (f.is_regular_file(ec) && gdk_pixbuf_get_file_info(f.path().c_str(),nullptr,nullptr)) return f.path();
        return {};
    }
    if (path.extension()==".xml") {
        auto doc=parse(path);
        for (auto n=doc?xmlDocGetRootElement(doc.get()):nullptr;n;n=n->next) {
            for (auto child=n->children;child;child=child->next)
                if (xmlStrEqual(child->name,BAD_CAST "static")) return field(child,"file");
        }
        return {};
    }
    return path;
}

struct Screensaver {
    GSettings *pictures=g_settings_new("org.cdos.desktop.background.screensaver");
    GSettings *slides=g_settings_new("org.cdos.desktop.background.slideshow");
    GSettings *session=g_settings_new("org.cdos.desktop.session");
    fs::path system="/usr/share/backgrounds/found";
    fs::path fallback=system/"default.svg";
    fs::path custom=fs::path(g_get_home_dir())/".cdos/screensaver";
    fs::path manifest=custom/"slideshow.xml";
    fs::path greeter="/usr/share/vos-login-qt/sources/accounts";
    GtkWidget *window=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    GtkWidget *preview=gtk_image_new(), *title=gtk_label_new("");
    GtkWidget *grid=gtk_flow_box_new(), *remove=gtk_button_new_with_label(_("Delete"));
    GtkWidget *login=gtk_check_button_new_with_label(_("Use for login greeter background"));
    GtkWidget *interval=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    bool slideshow=false;
    std::set<fs::path> folders;
    bool valid_manifest=true;
    ~Screensaver() { g_object_unref(session); g_object_unref(slides); g_object_unref(pictures); }
    GSettings *settings() { return slideshow?slides:pictures; }

    void load_folders()
    {
        if (!fs::exists(manifest)) return;
        auto doc=parse(manifest);
        auto root=doc?xmlDocGetRootElement(doc.get()):nullptr;
        if (!root || !xmlStrEqual(root->name,BAD_CAST "screensavers")) { valid_manifest=false; return; }
        for (auto n=root->children;n;n=n->next) {
            auto path=field(n,"path");
            if (!path.empty()) folders.insert(path);
        }
    }
    bool save_folders()
    {
        if (!valid_manifest) return false;
        string xml="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<screensavers>\n";
        for (auto &path:folders) {
            g_autofree char *row=g_markup_printf_escaped(
                "  <screensaver><name>%s</name><path>%s</path></screensaver>\n",
                path.filename().c_str(),path.c_str());
            xml+=row;
        }
        return save_file(manifest,xml+"</screensavers>\n");
    }
    void sync_login()
    {
        if (access(greeter.c_str(),W_OK)!=0) return;
        std::error_code ec;
        const string user=g_get_user_name();
        fs::path selected=first_image(picture(pictures));
        auto dest=greeter/(user+selected.extension().string());
        bool enabled=gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(login));
        if (enabled) {
            if (!gdk_pixbuf_get_file_info(selected.c_str(),nullptr,nullptr) ||
                !save_file(dest,read_file(selected))) {
                message(GTK_WINDOW(window),_("Cannot save login background.")); return;
            }
        }
        for (auto &file:fs::directory_iterator(greeter,ec))
            if (file.path().stem()==user && (!enabled || file.path()!=dest) &&
                file.is_regular_file(ec) && gdk_pixbuf_get_file_info(file.path().c_str(),nullptr,nullptr))
                fs::remove(file.path(),ec);
    }
    void update(const fs::path &path)
    {
        string file=first_image(path);
        g_autoptr(GdkPixbuf) pix=file.empty()?nullptr:gdk_pixbuf_new_from_file_at_scale(file.c_str(),180,103,TRUE,nullptr);
        gtk_image_set_from_pixbuf(GTK_IMAGE(preview),pix);
        gtk_label_set_text(GTK_LABEL(title),path.filename().c_str());
        bool removable=slideshow ? folders.count(path)>0 && path!=system :
            path.parent_path()==custom && path!=manifest && gdk_pixbuf_get_file_info(path.c_str(),nullptr,nullptr);
        gtk_widget_set_sensitive(remove,removable);
    }
    void choose(const fs::path &path)
    {
        g_settings_set_string(settings(),"picture-uri",path.c_str());
        update(path);
        if (!slideshow) sync_login();
    }
    void refresh()
    {
        gtk_widget_set_visible(login,!slideshow && access(greeter.c_str(),W_OK)==0);
        gtk_widget_set_visible(interval,slideshow);
        gtk_container_foreach(GTK_CONTAINER(grid),[](GtkWidget *child,gpointer){gtk_widget_destroy(child);},nullptr);
        std::set<fs::path> seen;
        auto tile=[&](fs::path path,string label) {
            std::error_code ec;
            if (path.empty() || !fs::exists(path,ec) || !seen.insert(path).second) return;
            auto file=first_image(path);
            g_autoptr(GdkPixbuf) pix=file.empty()?nullptr:gdk_pixbuf_new_from_file_at_scale(file.c_str(),126,75,TRUE,nullptr);
            if (!pix && !slideshow) return;
            auto b=gtk_button_new();
            auto box=gtk_box_new(GTK_ORIENTATION_VERTICAL,4);
            gtk_container_add(GTK_CONTAINER(b),box);
            pack(box,pix?gtk_image_new_from_pixbuf(pix):gtk_image_new_from_icon_name("folder",GTK_ICON_SIZE_DIALOG));
            auto caption=gtk_label_new(label.empty()?path.filename().c_str():label.c_str());
            gtk_label_set_max_width_chars(GTK_LABEL(caption),17);
            gtk_label_set_ellipsize(GTK_LABEL(caption),PANGO_ELLIPSIZE_END);
            pack(box,caption);
            gtk_widget_set_tooltip_text(b,path.c_str());
            on(b,"clicked",[this,path]{choose(path);});
            gtk_flow_box_insert(GTK_FLOW_BOX(grid),b,-1);
        };
        if (slideshow) {
            tile(system,_("DesktopBackgrounds"));
            for (auto &folder:folders) tile(folder,{});
        } else {
            std::error_code ec;
            for (auto &entry:fs::recursive_directory_iterator("/usr/share/background-properties",ec)) {
                if (entry.path().extension()!=".xml") continue;
                auto doc=parse(entry.path());
                auto root=doc?xmlDocGetRootElement(doc.get()):nullptr;
                for (auto n=root?root->children:nullptr;n;n=n->next) {
                    if (!xmlStrEqual(n->name,BAD_CAST "wallpaper")) continue;
                    auto deleted=xmlGetProp(n,BAD_CAST "deleted");
                    bool skip=xmlStrEqual(deleted,BAD_CAST "true");
                    xmlFree(deleted);
                    if (!skip) tile(field(n,"filename"),field(n,"name"));
                }
            }
            for (auto &dir:{system,custom})
                for (auto &entry:fs::directory_iterator(dir,ec))
                    if (entry.is_regular_file(ec) && entry.path()!=manifest) tile(entry.path(),{});
        }
        update(picture(settings()));
        gtk_widget_show_all(grid);
    }
    void add()
    {
        if (slideshow) {
            auto dir=file_dialog(GTK_WINDOW(window),_("Add from computer"),false,GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER);
            if (dir.empty() || dir==system || folders.count(dir)) return;
            if (first_image(dir).empty()) { message(GTK_WINDOW(window),_("No pictures found.")); return; }
            folders.insert(dir);
            if (!save_folders()) { folders.erase(dir); message(GTK_WINDOW(window),_("Cannot save slideshow.")); return; }
            choose(dir);
        } else {
            auto dlg=gtk_file_chooser_dialog_new(_("Add from computer"),GTK_WINDOW(window),GTK_FILE_CHOOSER_ACTION_OPEN,
                _("Cancel"),GTK_RESPONSE_CANCEL,_("Open"),GTK_RESPONSE_OK,nullptr);
            auto chooser=GTK_FILE_CHOOSER(dlg);
            gtk_file_chooser_set_select_multiple(chooser,TRUE);
            auto filter=gtk_file_filter_new();
            gtk_file_filter_add_pixbuf_formats(filter);
            gtk_file_chooser_add_filter(chooser,filter);
            if (gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_OK) {
                GSList *files=gtk_file_chooser_get_filenames(chooser);
                for (auto p=files;p;p=p->next) {
                    fs::path from=static_cast<char *>(p->data);
                    auto to=custom/from.filename();
                    std::error_code ec;
                    fs::create_directories(custom,ec);
                    if (from.extension()==".xml" || !gdk_pixbuf_get_file_info(from.c_str(),nullptr,nullptr)) continue;
                    if (fs::exists(to,ec)) {
                        if (fs::equivalent(from,to,ec)) { choose(to); continue; }
                        if (!message(GTK_WINDOW(dlg),_("Replace existing picture?"),true)) continue;
                    }
                    if (save_file(to,read_file(from))) choose(to);
                    else message(GTK_WINDOW(dlg),_("Cannot save picture."));
                }
                g_slist_free_full(files,g_free);
            }
            gtk_widget_destroy(dlg);
        }
        refresh();
    }
    void erase()
    {
        fs::path path=picture(settings());
        if (slideshow) {
            if (path==system || !folders.erase(path)) return;
            if (!save_folders()) { folders.insert(path); return; }
            choose(system);
        } else {
            if (path.parent_path()!=custom || path==manifest || !gdk_pixbuf_get_file_info(path.c_str(),nullptr,nullptr)) return;
            if (!message(GTK_WINDOW(window),_("Delete this picture?"),true)) return;
            if (unlink(path.c_str())) { message(GTK_WINDOW(window),_("Cannot delete picture.")); return; }
            choose(fallback);
        }
        refresh();
    }
    void start()
    {
        auto info=read_file("/etc/vos/info");
        if (info.find("CUSTOM_INFO=\"sugon\"")!=string::npos || info.find("CUSTOM_INFO=\"hygoncpu\"")!=string::npos) {
            system="/usr/share/backgrounds/hygoncpu";
            fallback=system/"HyGon_default.svg";
        }
        load_folders();
        gtk_window_set_title(GTK_WINDOW(window),_("Screensaver"));
        gtk_window_set_default_size(GTK_WINDOW(window),760,520);
        gtk_container_set_border_width(GTK_CONTAINER(window),18);
        auto box=gtk_box_new(GTK_ORIENTATION_VERTICAL,12);
        auto header=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);
        auto footer=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
        gtk_container_add(GTK_CONTAINER(window),box);
        pack(box,header);
        pack(header,preview);
        gtk_label_set_ellipsize(GTK_LABEL(title),PANGO_ELLIPSIZE_MIDDLE);
        pack(header,title,true);
        auto delay=[&](GtkWidget *row,const char *label,bool timeout,std::initializer_list<std::pair<int,const char *>> options) {
            pack(row,gtk_label_new(label));
            auto combo=GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
            for (auto &entry:options) gtk_combo_box_text_append(combo,std::to_string(entry.first).c_str(),entry.second);
            int value=timeout?g_settings_get_uint(session,"idle-delay"):g_settings_get_int(slides,"delay");
            gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo),std::to_string(value).c_str());
            if (timeout) gtk_widget_set_sensitive(GTK_WIDGET(combo),g_str_equal(g_get_user_name(),"secadm"));
            else g_settings_bind(slides,"slideshow-enabled",combo,"sensitive",G_SETTINGS_BIND_GET);
            on(combo,"changed",[=]{
                auto id=gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo));
                if (!id) return;
                int seconds=atoi(id);
                if (!timeout) g_settings_set_int(slides,"delay",seconds);
                else if (g_str_equal(g_get_user_name(),"secadm")) {
                    g_settings_set_uint(session,"idle-delay",seconds);
                    save_file("/opt/cdos-screensaver/cdos-screensaver.config","timeout: 0:"+std::to_string(seconds/60)+":0");
                }
            });
            pack(row,GTK_WIDGET(combo));
        };
        delay(header,_("Screensaver Timeout:"),true,{{300,_("5 minutes")},{600,_("10 minutes")},{900,_("15 minutes")}});
        delay(interval,_("Switching Frequency:"),false,{{15,_("15 seconds")},{30,_("30 seconds")},{60,_("1 minute")},
            {300,_("5 minutes")},{600,_("10 minutes")},{1800,_("30 minutes")},{3600,_("1 hour")},{21600,_("6 hours")},{86400,_("1 day")}});
        auto mode=GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
        gtk_combo_box_text_append_text(mode,_("Pictures"));
        gtk_combo_box_text_append_text(mode,_("Slide Show"));
        gtk_combo_box_set_active(GTK_COMBO_BOX(mode),0);
        on(mode,"changed",[=] {slideshow=gtk_combo_box_get_active(GTK_COMBO_BOX(mode))==1; refresh();});
        pack(box,GTK_WIDGET(mode));
        auto scroll=gtk_scrolled_window_new(nullptr,nullptr);
        gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(grid),GTK_SELECTION_NONE);
        gtk_container_add(GTK_CONTAINER(scroll),grid);
        pack(box,scroll,true);
        pack(box,footer);
        pack(footer,button(_("Add from computer"),[this]{add();}));
        on(remove,"clicked",[this]{erase();});
        pack(footer,remove);
        pack(footer,login);
        pack(footer,interval);
        g_settings_bind(pictures,"use-for-greeter",login,"active",G_SETTINGS_BIND_DEFAULT);
        on(login,"toggled",[this]{sync_login();});
        g_settings_set_boolean(pictures,"lock-enabled",TRUE);
        on(window,"destroy",[]{gtk_main_quit();});
        gtk_widget_show_all(window);
        refresh();
        gtk_main();
        g_settings_sync();
    }
};
int main(int argc,char **argv)
{
    init(argc,argv);
    Screensaver saver;
    saver.start();
}
