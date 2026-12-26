#include "tools.hpp"
#define GMENU_I_KNOW_THIS_IS_UNSTABLE
#include <gmenu-tree.h>
#include <libxml/parser.h>
#include <map>

using Path = Strings;
struct Item {
    string id, label, file, icon;
    bool directory=false, visible=true;
};
static string icon_name(GIcon *icon)
{
    return icon && G_IS_THEMED_ICON(icon) ? g_themed_icon_get_names(G_THEMED_ICON(icon))[0] :
           icon ? "application-x-executable" : "folder";
}
static string content(xmlNode *n)
{
    xmlChar *p=xmlNodeGetContent(n);
    string s=p?reinterpret_cast<char *>(p):"";
    xmlFree(p);
    return s;
}
static xmlNode *child(xmlNode *parent,const char *name,const string &text={})
{
    return xmlNewTextChild(parent,nullptr,BAD_CAST name,text.empty()?nullptr:BAD_CAST text.c_str());
}
static void drop(xmlNode *node)
{
    xmlUnlinkNode(node);
    xmlFreeNode(node);
}
static void remove_tags(xmlNode *node,const char *tag)
{
    for (auto p=node->children; p;) {
        auto next=p->next;
        if (xmlStrEqual(p->name,BAD_CAST tag)) drop(p);
        p=next;
    }
}
static xmlNode *submenu(xmlNode *parent,const string &name)
{
    for (auto n=parent->children;n;n=n->next) {
        if (!xmlStrEqual(n->name,BAD_CAST "Menu")) continue;
        for (auto field=n->children;field;field=field->next)
            if (xmlStrEqual(field->name,BAD_CAST "Name") && content(field)==name) return n;
    }
    auto node=child(parent,"Menu");
    child(node,"Name",name);
    return node;
}

class Editor {
    UI ui{"/usr/share/found-menu-editor/window.ui"};
    GtkWindow *window=GTK_WINDOW(ui["mainwindow"]);
    GtkTreeView *left=GTK_TREE_VIEW(ui["menu_tree"]), *right=GTK_TREE_VIEW(ui["item_tree"]);
    GtkTreeStore *menus=gtk_tree_store_new(3,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT);
    GtkListStore *items=gtk_list_store_new(4,G_TYPE_BOOLEAN,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT);
    const fs::path file=fs::path(g_get_user_config_dir())/"menus/found-applications.menu";
    std::unique_ptr<xmlDoc,decltype(&xmlFreeDoc)> doc{nullptr,xmlFreeDoc};
    std::map<Path,std::vector<Item>> data;
    std::vector<Path> paths;
    Path current, copied_from;
    Item copied;
    bool cut=false;
    xmlNode *node(const Path &path)
    {
        auto root=xmlDocGetRootElement(doc.get());
        for (auto &part:path) root=submenu(root,part);
        return root;
    }
    bool open()
    {
        if (fs::exists(file)) {
            doc.reset(xmlReadFile(file.c_str(),nullptr,XML_PARSE_NONET|XML_PARSE_NOBLANKS));
            auto root=doc?xmlDocGetRootElement(doc.get()):nullptr;
            if (!root || !xmlStrEqual(root->name,BAD_CAST "Menu")) {
                message(window,_("Cannot read the user menu.")); return false;
            }
        } else {
            doc.reset(xmlNewDoc(BAD_CAST "1.0"));
            auto root=xmlNewNode(nullptr,BAD_CAST "Menu");
            xmlDocSetRootElement(doc.get(),root);
            child(root,"Name","Applications");
            auto merge=child(root,"MergeFile","/etc/xdg/menus/found-applications.menu");
            xmlNewProp(merge,BAD_CAST "type",BAD_CAST "parent");
        }
        return true;
    }
    void save()
    {
        xmlChar *bytes=nullptr;
        int len=0;
        xmlDocDumpFormatMemoryEnc(doc.get(),&bytes,&len,"UTF-8",1);
        bool ok=bytes && save_file(file,string(reinterpret_cast<char *>(bytes),len));
        xmlFree(bytes);
        if (!ok) { message(window,_("Cannot save menu.")); open(); }
        reload();
    }
    void scan(GMenuTreeDirectory *dir,GtkTreeIter *parent,const Path &path)
    {
        GtkTreeIter row;
        gtk_tree_store_append(menus,&row,parent);
        gtk_tree_store_set(menus,&row,0,icon_name(gmenu_tree_directory_get_icon(dir)).c_str(),
            1,gmenu_tree_directory_get_name(dir),2,int(paths.size()),-1);
        paths.push_back(path);
        auto &entries=data[path];
        auto iter=gmenu_tree_directory_iter(dir);
        for (;;) {
            auto kind=gmenu_tree_iter_next(iter);
            if (kind==GMENU_TREE_ITEM_INVALID) break;
            if (kind==GMENU_TREE_ITEM_DIRECTORY) {
                auto sub=gmenu_tree_iter_get_directory(iter);
                auto id=gmenu_tree_directory_get_menu_id(sub);
                auto filename=gmenu_tree_directory_get_desktop_file_path(sub);
                entries.push_back({id,gmenu_tree_directory_get_name(sub),filename?filename:"",
                    icon_name(gmenu_tree_directory_get_icon(sub)),true,!gmenu_tree_directory_get_is_nodisplay(sub)});
                Path next=path;
                next.emplace_back(id);
                scan(sub,&row,next);
                gmenu_tree_item_unref(sub);
            } else if (kind==GMENU_TREE_ITEM_ENTRY) {
                auto app=gmenu_tree_iter_get_entry(iter);
                auto info=G_APP_INFO(gmenu_tree_entry_get_app_info(app));
                auto id=gmenu_tree_entry_get_desktop_file_id(app);
                auto filename=gmenu_tree_entry_get_desktop_file_path(app);
                if (info && id && filename)
                    entries.push_back({id,g_app_info_get_display_name(info),filename,
                        icon_name(g_app_info_get_icon(info)),false,
                        !gmenu_tree_entry_get_is_excluded(app) && !gmenu_tree_entry_get_is_nodisplay_recurse(app)});
                gmenu_tree_item_unref(app);
            }
        }
        gmenu_tree_iter_unref(iter);
    }
    void reload()
    {
        auto tree=gmenu_tree_new("found-applications.menu",GMenuTreeFlags(
            GMENU_TREE_FLAGS_INCLUDE_EXCLUDED|GMENU_TREE_FLAGS_INCLUDE_NODISPLAY|GMENU_TREE_FLAGS_SHOW_EMPTY));
        g_autoptr(GError) error=nullptr;
        if (!gmenu_tree_load_sync(tree,&error)) {
            message(window,error?error->message:_("Cannot read menu.")); g_object_unref(tree); return;
        }
        auto root=gmenu_tree_get_root_directory(tree);
        if (!root) { g_object_unref(tree); return; }
        Path previous=current;
        gtk_tree_store_clear(menus);
        paths.clear();
        data.clear();
        scan(root,nullptr,{});
        gmenu_tree_item_unref(root);
        g_object_unref(tree);
        if (!data.count(previous)) previous.clear();
        GtkTreeIter it;
        if (!gtk_tree_model_get_iter_first(GTK_TREE_MODEL(menus),&it)) return;
        for (auto &dir:previous) {
            GtkTreeIter sub;
            if (!gtk_tree_model_iter_children(GTK_TREE_MODEL(menus),&sub,&it)) break;
            do {
                int index;
                gtk_tree_model_get(GTK_TREE_MODEL(menus),&sub,2,&index,-1);
                if (paths[index].back()==dir) { it=sub; break; }
            } while (gtk_tree_model_iter_next(GTK_TREE_MODEL(menus),&sub));
        }
        auto path=gtk_tree_model_get_path(GTK_TREE_MODEL(menus),&it);
        gtk_tree_view_expand_to_path(left,path);
        gtk_tree_view_set_cursor(left,path,nullptr,FALSE);
        gtk_tree_path_free(path);
        populate();
    }
    void populate()
    {
        GtkTreeIter it;
        if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(left),nullptr,&it)) return;
        int index;
        gtk_tree_model_get(GTK_TREE_MODEL(menus),&it,2,&index,-1);
        current=paths.at(index);
        gtk_list_store_clear(items);
        int i=0;
        for (auto &item:data[current])
            gtk_list_store_insert_with_values(items,nullptr,-1,0,item.visible,1,item.icon.c_str(),
                                               2,item.label.c_str(),3,i++,-1);
    }
    int selected()
    {
        GtkTreeIter it;
        int index=-1;
        if (gtk_tree_selection_get_selected(gtk_tree_view_get_selection(right),nullptr,&it))
            gtk_tree_model_get(GTK_TREE_MODEL(items),&it,3,&index,-1);
        return index;
    }
    void include(const Path &where,const string &id,bool visible)
    {
        auto root=node(where);
        for (auto n=root->children;n;n=n->next) {
            if (!xmlStrEqual(n->name,BAD_CAST "Include") && !xmlStrEqual(n->name,BAD_CAST "Exclude")) continue;
            for (auto p=n->children;p;) {
                auto next=p->next;
                if (xmlStrEqual(p->name,BAD_CAST "Filename") && content(p)==id) drop(p);
                p=next;
            }
        }
        child(child(root,visible?"Include":"Exclude"),"Filename",id);
    }
    void toggle(int i,bool deleting=false)
    {
        if (i<0) return;
        auto entry=data[current].at(i);
        bool visible=!deleting && !entry.visible;
        if (deleting && !message(window,string(_("Remove from menu?"))+" "+entry.label,true)) return;
        if (entry.directory && deleting) {
            auto sub=submenu(node(current),entry.id);
            remove_tags(sub,"NotDeleted");
            child(sub,"Deleted");
        } else {
            if (!entry.file.empty()) {
                g_autoptr(GKeyFile) key=g_key_file_new();
                if (!g_key_file_load_from_file(key,entry.file.c_str(),
                    GKeyFileFlags(G_KEY_FILE_KEEP_COMMENTS|G_KEY_FILE_KEEP_TRANSLATIONS),nullptr)) return;
                bool hidden=g_key_file_get_boolean(key,"Desktop Entry","NoDisplay",nullptr);
                if (entry.directory || (visible && hidden)) {
                    auto dest=fs::path(g_get_user_data_dir())/(entry.directory?"desktop-directories":"applications")/
                              (entry.directory?fs::path(entry.file).filename():fs::path(entry.id).filename());
                    g_key_file_set_boolean(key,"Desktop Entry","NoDisplay",!visible);
                    g_autofree char *text=g_key_file_to_data(key,nullptr,nullptr);
                    if (!save_file(dest,text)) {message(window,_("Cannot save changes.")); return;}
                }
            }
            if (!entry.directory) include(current,entry.id,visible);
        }
        save();
    }
    void edit(bool create,bool directory)
    {
        auto path=current;
        string source;
        if (!create) {
            int i=selected();
            if (i<0) return;
            auto entry=data[current].at(i);
            directory=entry.directory;
            source=entry.file;
            if (source.empty()) return;
        } else {
            g_autofree char *uuid=g_uuid_string_random();
            source=fs::path(g_get_user_data_dir())/(directory?"desktop-directories":"applications")/
                   ("found-"+string(uuid)+(directory?".directory":".desktop"));
        }
        if (!run({"/usr/bin/found-launcher-editor","-m",directory?"directory":"launcher","-o",source})) return;
        if (!create) {reload();return;}
        auto filename=fs::path(source).filename();
        if (directory) child(submenu(node(path),filename.stem()),"Directory",filename);
        else include(path,filename,true);
        save();
    }
    void move(int step)
    {
        int i=selected(), j=i+step;
        auto &entries=data[current];
        if (i<0 || j<0 || j>=int(entries.size())) return;
        std::swap(entries[i],entries[j]);
        auto root=node(current);
        remove_tags(root,"Layout");
        auto layout=child(root,"Layout");
        for (auto &entry:entries) child(layout,entry.directory?"Menuname":"Filename",entry.id);
        xmlNewProp(child(layout,"Merge"),BAD_CAST "type",BAD_CAST "all");
        save();
        auto path=gtk_tree_path_new_from_indices(j,-1);
        gtk_tree_view_set_cursor(right,path,nullptr,FALSE);
        gtk_tree_path_free(path);
    }
    void clipboard(bool moving)
    {
        int i=selected();
        if (i<0) return;
        copied=data[current][i];
        copied_from=current;
        cut=moving;
    }
    void paste()
    {
        if (copied.id.empty()) return;
        Path dest=current;
        int i=selected();
        if (i>=0 && data[current][i].directory) dest.push_back(data[current][i].id);
        if (dest==copied_from) return;
        if (!copied.directory) {
            if (cut) include(copied_from,copied.id,false);
            include(dest,copied.id,true);
        } else {
            Path source=copied_from;
            source.push_back(copied.id);
            if (dest.size()>=source.size() && std::equal(source.begin(),source.end(),dest.begin())) return;
            auto sub=submenu(node(dest),copied.id);
            if (!copied.file.empty()) child(sub,"Directory",fs::path(copied.file).filename());
            Path target=dest;
            target.push_back(copied.id);
            copy_children(source,target);
            if (cut) child(node(source),"Deleted");
        }
        copied={};
        save();
    }
    void copy_children(const Path &from,const Path &to)
    {
        for (auto &item:data[from]) {
            if (!item.visible) continue;
            if (!item.directory) include(to,item.id,true);
            else {
                Path src=from,dst=to;
                src.push_back(item.id);
                dst.push_back(item.id);
                if (!item.file.empty()) child(node(dst),"Directory",fs::path(item.file).filename());
                copy_children(src,dst);
            }
        }
    }
public:
    ~Editor() {g_object_unref(menus);g_object_unref(items);}
    int start()
    {
        if (!open()) return 1;
        gtk_tree_view_set_model(left,GTK_TREE_MODEL(menus));
        gtk_tree_view_set_model(right,GTK_TREE_MODEL(items));
        auto toggle_cell=gtk_cell_renderer_toggle_new();
        gtk_tree_view_insert_column_with_attributes(right,-1,_("Show"),toggle_cell,"active",0,nullptr);
        g_signal_connect(toggle_cell,"toggled",G_CALLBACK(+[](GtkCellRendererToggle *,char *path,Editor *self){
            self->toggle(atoi(path));}),this);
        for (auto view:{left,right}) {
            int offset=view==left?0:1;
            gtk_tree_view_insert_column_with_attributes(view,-1,"",gtk_cell_renderer_pixbuf_new(),"icon-name",offset,nullptr);
            gtk_tree_view_insert_column_with_attributes(view,-1,view==left?_("Menus"):_("Items"),
                gtk_cell_renderer_text_new(),"text",offset+1,nullptr);
        }
        on(gtk_tree_view_get_selection(left),"changed",[this]{populate();});
        on(ui["close_button"],"clicked",[this]{gtk_widget_destroy(GTK_WIDGET(window));});
        on(ui["new_item_button"],"clicked",[this]{edit(true,false);});
        on(ui["new_menu_button"],"clicked",[this]{edit(true,true);});
        on(ui["move_up_button"],"clicked",[this]{move(-1);});
        on(ui["move_down_button"],"clicked",[this]{move(1);});
        auto bind=[&](string key,Action fn) {
            auto w=ui[(key+"_button").c_str()];
            gtk_widget_set_sensitive(w,TRUE);
            on(w,"clicked",fn);
            on(gtk_builder_get_object(ui.builder,("edit_"+key).c_str()),"activate",fn);
        };
        bind("properties",[this]{edit(false,false);});
        bind("delete",[this]{toggle(selected(),true);});
        bind("cut",[this]{clipboard(true);});
        bind("copy",[this]{clipboard(false);});
        bind("paste",[this]{paste();});
        g_signal_connect(right,"row-activated",G_CALLBACK(+[](GtkTreeView *,GtkTreePath *,GtkTreeViewColumn *,Editor *self) {
            self->edit(false,false);}),this);
        g_signal_connect(right,"key-press-event",G_CALLBACK(+[](GtkWidget *,GdkEventKey *e,Editor *self)->gboolean {
            if (e->keyval==GDK_KEY_Delete) {self->toggle(self->selected(),true);return TRUE;}
            return FALSE;}),this);
        g_signal_connect(right,"button-press-event",G_CALLBACK(+[](GtkTreeView *v,GdkEventButton *e,Editor *self)->gboolean {
            if (e->button!=3) return FALSE;
            GtkTreePath *p=nullptr;
            if (!gtk_tree_view_get_path_at_pos(v,e->x,e->y,&p,nullptr,nullptr,nullptr)) return FALSE;
            gtk_tree_view_set_cursor(v,p,nullptr,FALSE);
            gtk_tree_path_free(p);
            gtk_menu_popup_at_pointer(GTK_MENU(self->ui["edit_menu"]),reinterpret_cast<GdkEvent *>(e));
            return TRUE;}),this);
        on(ui["restore_button"],"clicked",[this]{
            if (!fs::exists(file) || !message(window,_("Restore System Configuration"),true)) return;
            std::error_code ec;
            fs::rename(file,file.string()+".bak."+std::to_string(g_get_real_time()),ec);
            if (ec) message(window,ec.message());
            else if (open()) reload();
        });
        reload();
        show(GTK_WIDGET(window));
        return 0;
    }
};
int main(int argc,char **argv)
{
    init(argc,argv);
    Editor editor;
    return editor.start();
}
