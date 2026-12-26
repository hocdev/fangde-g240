#include "tools.hpp"
#include <grp.h>
#include <pwd.h>
#include <set>
extern "C" {
#include <act/act.h>
}

static std::set<string> groups(const string &user = {})
{
    std::set<string> result;
    setgrent();
    while (auto entry = getgrent()) {
        if (user.empty()) result.insert(entry->gr_name);
        else for (auto p=entry->gr_mem; p && *p; ++p)
            if (user==*p) result.insert(entry->gr_name);
    }
    endgrent();
    return result;
}

static string join(const std::set<string> &names)
{
    string result;
    for (const auto &name:names) {
        if (!result.empty()) result += ",";
        result += name;
    }
    return result;
}

static bool primary(const string &name)
{
    auto group = getgrnam(name.c_str());
    if (!group) return true;
    auto gid = group->gr_gid;
    bool used = false;
    setpwent();
    while (auto p=getpwent())
        if (p->pw_gid==gid) { used = true; break; }
    endpwent();
    return used;
}

static string selected(GtkTreeView *view)
{
    GtkTreeModel *model;
    GtkTreeIter it;
    if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(view),&model,&it)) return {};
    g_autofree char *name = nullptr;
    gtk_tree_model_get(model,&it,0,&name,-1);
    return name ? name : "";
}

struct Accounts {
    UI ui{"/usr/share/found-accounts-manager/window.ui"};
    GtkWindow *window = GTK_WINDOW(ui["main_window"]);
    GtkTreeView *users = GTK_TREE_VIEW(ui["treeview_users"]);
    GtkTreeView *list = GTK_TREE_VIEW(ui["treeview_groups"]);
    GtkWidget *membership = gtk_button_new();
    ActUserManager *service = act_user_manager_get_default();

    bool change(Strings args)
    {
        if (geteuid()!=0) args.insert(args.begin(),"/usr/bin/pkexec");
        if (run(args)) return true;
        message(window,_("Unable to change groups. Check permissions and the group name."));
        return false;
    }
    void refresh()
    {
        auto user = selected(users);
        gtk_widget_set_visible(ui["box_users"],!user.empty());
        if (!user.empty()) {
            auto names = join(groups(user));
            gtk_button_set_label(GTK_BUTTON(membership),names.empty()?_("Groups"):names.c_str());
        }
    }
    void edit_members()
    {
        auto user = selected(users);
        if (user.empty()) return;
        auto current = groups(user);
        auto dialog = gtk_dialog_new_with_buttons((user+" "+_("Groups belongs")).c_str(),window,
            GTK_DIALOG_MODAL,_("Cancel"),GTK_RESPONSE_CANCEL,_("OK"),GTK_RESPONSE_OK,nullptr);
        gtk_window_set_default_size(GTK_WINDOW(dialog),300,480);
        auto scroll = gtk_scrolled_window_new(nullptr,nullptr);
        auto box = gtk_box_new(GTK_ORIENTATION_VERTICAL,2);
        gtk_container_add(GTK_CONTAINER(scroll),box);
        pack(gtk_dialog_get_content_area(GTK_DIALOG(dialog)),scroll,true);
        std::vector<GtkWidget *> choices;
        for (auto &name:groups()) {
            auto w = gtk_check_button_new_with_label(name.c_str());
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),current.count(name));
            gtk_widget_set_sensitive(w,name!="root");
            choices.push_back(w);
            pack(box,w);
        }
        gtk_widget_show_all(dialog);
        if (gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_OK) {
            std::set<string> names;
            for (auto w:choices)
                if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)))
                    names.insert(gtk_button_get_label(GTK_BUTTON(w)));
            if (names!=current && change({"/usr/sbin/usermod","-G",join(names),"--",user})) refresh();
        }
        gtk_widget_destroy(dialog);
    }
    void load_users()
    {
        g_autoptr(GtkListStore) model = gtk_list_store_new(3,G_TYPE_STRING,GDK_TYPE_PIXBUF,G_TYPE_STRING);
        g_autoptr(GSList) accounts = act_user_manager_list_users(service);
        for (auto it=accounts;it;it=it->next) {
            auto user = ACT_USER(it->data);
            auto name = act_user_get_user_name(user);
            if (!name) continue;
            auto real = act_user_get_real_name(user);
            auto file = act_user_get_icon_file(user);
            if (!file || !g_file_test(file,G_FILE_TEST_IS_REGULAR)) file="/usr/share/faces/user-generic.png";
            g_autoptr(GdkPixbuf) icon = gdk_pixbuf_new_from_file_at_scale(file,48,48,TRUE,nullptr);
            gtk_list_store_insert_with_values(model,nullptr,-1,0,name,1,icon,2,real && *real ? real:name,-1);
        }
        gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(model),2,GTK_SORT_ASCENDING);
        gtk_tree_view_set_model(users,GTK_TREE_MODEL(model));
        refresh();
    }
    void selection()
    {
        auto name = selected(list);
        bool allowed = !name.empty() && name!="root" && name!="sudo";
        gtk_widget_set_sensitive(ui["button_edit_group"],allowed);
        gtk_widget_set_sensitive(ui["button_delete_group"],allowed && !primary(name));
    }
    void reload()
    {
        g_autoptr(GtkListStore) model = gtk_list_store_new(1,G_TYPE_STRING);
        for (auto &name:groups()) gtk_list_store_insert_with_values(model,nullptr,-1,0,name.c_str(),-1);
        gtk_tree_view_set_model(list,GTK_TREE_MODEL(model));
        selection();
        refresh();
    }
    void edit(string old)
    {
        if (old=="root" || old=="sudo") return;
        auto dlg = gtk_dialog_new_with_buttons(old.empty()?_("Add Group"):_("Edit Group"),window,
            GTK_DIALOG_MODAL,_("Cancel"),GTK_RESPONSE_CANCEL,_("OK"),GTK_RESPONSE_OK,nullptr);
        auto entry = GTK_ENTRY(gtk_entry_new());
        gtk_entry_set_max_length(entry,32);
        gtk_entry_set_text(entry,old.c_str());
        gtk_entry_set_activates_default(entry,TRUE);
        gtk_dialog_set_default_response(GTK_DIALOG(dlg),GTK_RESPONSE_OK);
        pack(gtk_dialog_get_content_area(GTK_DIALOG(dlg)),GTK_WIDGET(entry));
        gtk_widget_show_all(dlg);
        while (gtk_dialog_run(GTK_DIALOG(dlg))==GTK_RESPONSE_OK) {
            g_autofree char *name = g_ascii_strdown(gtk_entry_get_text(entry),-1);
            if (old==name && !old.empty()) break;
            if (!g_regex_match_simple("^[a-z_][a-z0-9_-]{0,31}$",name,GRegexCompileFlags(0),GRegexMatchFlags(0)) || getgrnam(name)) {
                message(GTK_WINDOW(dlg),_("Invalid or duplicate group name.")); continue;
            }
            if (old.empty() ? change({"/usr/sbin/groupadd","--",name}) :
                              change({"/usr/sbin/groupmod","-n",name,"--",old})) reload();
            break;
        }
        gtk_widget_destroy(dlg);
    }
    void start(bool group_tab)
    {
        gtk_window_set_title(window,_("Users and Groups"));
        gtk_window_set_keep_above(window,TRUE);
        gtk_label_set_text(GTK_LABEL(ui["label_users"]),_("User Group"));
        gtk_label_set_text(GTK_LABEL(ui["label_groups"]),_("User Groups Settings"));
        gtk_tree_view_insert_column_with_attributes(users,-1,"",gtk_cell_renderer_pixbuf_new(),"pixbuf",1,nullptr);
        gtk_tree_view_insert_column_with_attributes(users,-1,"",gtk_cell_renderer_text_new(),"text",2,nullptr);
        gtk_tree_view_insert_column_with_attributes(list,-1,"",gtk_cell_renderer_text_new(),"text",0,nullptr);
        gtk_container_add(GTK_CONTAINER(ui["box_users"]),membership);
        on(membership,"clicked",[this]{ edit_members(); });
        on(gtk_tree_view_get_selection(users),"changed",[this]{ refresh(); });
        on(gtk_tree_view_get_selection(list),"changed",[this]{ selection(); });
        on(ui["button_add_group"],"clicked",[this]{ edit({}); });
        on(ui["button_edit_group"],"clicked",[this]{ edit(selected(list)); });
        on(ui["button_delete_group"],"clicked",[this]{
            auto name = selected(list);
            if (name.empty() || name=="root" || name=="sudo" || primary(name)) return;
            if (message(window,string(_("Delete group"))+" "+name+"?",true) &&
                change({"/usr/sbin/groupdel","--",name})) reload();
        });
        auto load = +[](ActUserManager *m,GParamSpec *,Accounts *self) {
            gboolean loaded = FALSE;
            g_object_get(m,"is-loaded",&loaded,nullptr);
            if (loaded) self->load_users();
        };
        g_signal_connect(service,"notify::is-loaded",G_CALLBACK(load),this);
        gtk_widget_show_all(GTK_WIDGET(window));
        if (group_tab) gtk_notebook_set_current_page(GTK_NOTEBOOK(ui["notebook1"]),1);
        reload();
        load(service,nullptr,this);
        on(window,"destroy",[]{gtk_main_quit();});
        gtk_main();
        g_signal_handlers_disconnect_by_data(service,this);
    }
};
int main(int argc,char **argv)
{
    init(argc,argv);
    Accounts manager;
    manager.start(argc>1 && g_str_equal(argv[1],"-g"));
}
