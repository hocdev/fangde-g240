#include "tools.hpp"
#include <sys/file.h>
#include <fcntl.h>
#include <libxml/parser.h>

struct Output {
    string name;
    Strings modes;
    bool primary;
    string saved;
};
static fs::path config() { return fs::path(g_get_user_config_dir())/"mode.config"; }

static void read_layout(std::vector<Output> &outputs)
{
    auto path=config().parent_path()/"monitors.xml";
    if (!g_file_test(path.c_str(),G_FILE_TEST_IS_REGULAR)) return;
    auto doc=xmlReadFile(path.c_str(),nullptr,XML_PARSE_NONET|XML_PARSE_NOWARNING|XML_PARSE_NOERROR);
    if (!doc) return;
    auto root=xmlDocGetRootElement(doc);
    for (auto group=root?root->children:nullptr;group;group=group->next) {
        for (auto node=group->children;node;node=node->next) {
            if (!xmlStrEqual(node->name,BAD_CAST "output")) continue;
            auto name=xmlGetProp(node,BAD_CAST "name");
            if (!name) continue;
            auto it=std::find_if(outputs.begin(),outputs.end(),[&](const Output &o) {
                return o.name==reinterpret_cast<char *>(name);
            });
            xmlFree(name);
            if (it==outputs.end()) continue;
            string width,height;
            for (auto n=node->children;n;n=n->next) {
                if (n->type!=XML_ELEMENT_NODE) continue;
                auto text=xmlNodeGetContent(n);
                if (!text) continue;
                if (xmlStrEqual(n->name,BAD_CAST "width")) width=reinterpret_cast<char *>(text);
                if (xmlStrEqual(n->name,BAD_CAST "height")) height=reinterpret_cast<char *>(text);
                if (xmlStrEqual(n->name,BAD_CAST "primary")) it->primary=xmlStrEqual(text,BAD_CAST "yes");
                xmlFree(text);
            }
            auto mode=width+"x"+height;
            if (std::find(it->modes.begin(),it->modes.end(),mode)!=it->modes.end()) it->saved=mode;
        }
    }
    xmlFreeDoc(doc);
}

static bool apply(int mode)
{
    string query;
    if (!run({"xrandr","--query"}, &query)) return false;
    std::vector<Output> outputs;
    std::istringstream input(query);
    bool connected = false;
    for (string line; std::getline(input,line);) {
        std::istringstream fields(line);
        string first, second;
        if (!(fields >> first)) continue;
        if (!g_ascii_isspace(line.front())) {
            fields >> second;
            connected = second == "connected";
            if (connected) outputs.push_back({first,{},line.find(" primary ") != string::npos,{}});
        } else if (connected && first.find('x') != string::npos)
            outputs.back().modes.push_back(first);
    }
    if (outputs.empty() || (outputs.size()<2 && mode!=1)) return false;
    read_layout(outputs);
    auto &first = outputs.front();
    Strings args{"xrandr","--output",first.name};
    if (outputs.size()==1) args.push_back("--auto");
    else {
        auto &second = outputs[1];
        if (mode==1 || mode==3) {
            const auto &enable = mode==1 ? first : second;
            const auto &disable = mode==1 ? second : first;
            args={"xrandr","--output",disable.name,"--off","--output",enable.name};
            if (enable.saved.empty()) args.push_back("--auto");
            else args.insert(args.end(),{"--mode",enable.saved});
        } else if (mode==2) {
            for (auto &res : first.modes) {
                if (std::find(second.modes.begin(),second.modes.end(),res)==second.modes.end()) continue;
                args.insert(args.end(),{"--mode",res,"--output",second.name,"--primary","--mode",res,"--same-as",first.name});
                break;
            }
            if (args.size()==3) return false;
        } else {
            if (second.primary) std::swap(first,second);
            args = {"xrandr","--output",first.name,"--auto","--primary",
                    "--output",second.name,"--auto","--right-of",first.name};
        }
    }
    if (!run(args)) return false;
    if (mode==1 && outputs.size()>1)
        run({"/bin/bash","/usr/share/found-monitors-switcher/audio2analog.sh"});
    return save_file(config(), std::to_string(mode));
}

int main(int argc,char **argv)
{
    init(argc,argv);
    if (argc>1) {
        if (strlen(argv[1])!=1 || argv[1][0]<'1' || argv[1][0]>'4') return 2;
        return apply(argv[1][0]-'0') ? 0 : 1;
    }
    auto lock = fs::path(g_get_user_runtime_dir())/"found-monitors-switcher.lock";
    int fd = open(lock.c_str(),O_CREAT|O_RDWR|O_CLOEXEC,0600);
    if (fd>=0 && flock(fd,LOCK_EX|LOCK_NB)) return 0;
    auto window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window),_("Cinnamon Multi-Monitor Switcher"));
    gtk_window_set_decorated(GTK_WINDOW(window),FALSE);
    gtk_window_set_position(GTK_WINDOW(window),GTK_WIN_POS_CENTER);
    gtk_window_set_default_size(GTK_WINDOW(window),350,270);
    gtk_container_set_border_width(GTK_CONTAINER(window),10);
    auto box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,6);
    gtk_container_add(GTK_CONTAINER(window),box);
    string selected = read_file(config());
    const char *names[] = {"internal","mirror","dock","extension"};
    const char *titles[] = {_("Internal"),_("Mirror"),_("External"),_("Extend")};
    for (int i=0;i<4;++i) {
        auto b = gtk_button_new();
        string path = "/usr/share/found-monitors-switcher/icons/";
        gtk_container_add(GTK_CONTAINER(b),gtk_image_new_from_file((path+names[i]+".png").c_str()));
        gtk_widget_set_tooltip_text(b,titles[i]);
        pack(box,b,true);
        if (selected==std::to_string(i+1) || (selected.empty() && i==3)) gtk_widget_grab_focus(b);
        on(b,"clicked",[=] {
            gtk_widget_hide(window);
            if (!apply(i+1)) message(nullptr,_("Could not switch displays."));
            gtk_widget_destroy(window);
        });
    }
    g_signal_connect(window,"key-press-event",G_CALLBACK(+[](GtkWidget *w,GdkEventKey *e,gpointer)->gboolean {
        if (e->keyval==GDK_KEY_Escape) { gtk_widget_destroy(w); return TRUE; }
        if (e->keyval==GDK_KEY_p || e->keyval==GDK_KEY_F10) {
            if (!gtk_widget_child_focus(w,GTK_DIR_TAB_FORWARD))
                gtk_widget_child_focus(w,GTK_DIR_TAB_FORWARD);
            return TRUE;
        }
        return FALSE;
    }),nullptr);
    g_signal_connect(window,"focus-out-event",G_CALLBACK(+[](GtkWidget *w,GdkEvent *,gpointer)->gboolean {
        if (gtk_widget_get_visible(w)) gtk_widget_destroy(w);
        return FALSE;
    }),nullptr);
    show(window);
}
