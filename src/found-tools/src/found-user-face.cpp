#include "tools.hpp"
extern "C" {
#include <act/act.h>
}

static void activate(GtkApplication *app, gpointer)
{
    if (auto existing = gtk_application_get_active_window(app)) {
        gtk_window_present(existing);
        return;
    }
    UI ui("/usr/share/found-user-face/window.ui");
    auto window = GTK_WINDOW(ui["main_window"]);
    gtk_window_set_application(window, app);
    gtk_window_set_title(window, _("Avatar Switch"));
    style("/usr/share/found-user-face/style.css");
    auto user = act_user_manager_get_user_by_id(act_user_manager_get_default(), getuid());
    auto preview = GTK_IMAGE(ui["rectangle_avatar"]);
    auto selected = std::make_shared<string>();
    auto choose = [=](const string &path) {
        g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_file_at_scale(path.c_str(), 100, 100, TRUE, nullptr);
        if (pix) {
            gtk_image_set_from_pixbuf(preview, pix);
            *selected = path;
        }
    };
    choose("/usr/share/faces/user-generic.png");
    selected->clear();
    auto refresh = +[](ActUser *account, GParamSpec *, GtkImage *image) {
        const char *path = act_user_get_icon_file(account);
        if (!path || g_object_get_data(G_OBJECT(image), "selected")) return;
        g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_file_at_scale(path,100,100,TRUE,nullptr);
        if (pix) gtk_image_set_from_pixbuf(image,pix);
    };
    g_signal_connect_object(user,"notify::is-loaded",G_CALLBACK(refresh),preview,G_CONNECT_DEFAULT);
    if (act_user_is_loaded(user)) refresh(user,nullptr,preview);
    auto grid = gtk_grid_new();
    gtk_widget_set_name(grid, "items_grid");
    gtk_grid_set_row_spacing(GTK_GRID(grid),12);
    gtk_grid_set_column_spacing(GTK_GRID(grid),12);
    gtk_container_add(GTK_CONTAINER(ui["avatar_sw"]), grid);
    Strings paths;
    std::error_code ec;
    for (auto &entry : fs::directory_iterator("/usr/share/faces",ec))
        if (entry.is_regular_file(ec)) paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    int i = 0;
    for (auto &path : paths) {
        g_autoptr(GdkPixbuf) pix = gdk_pixbuf_new_from_file_at_scale(path.c_str(),48,48,TRUE,nullptr);
        if (!pix) continue;
        auto item = gtk_button_new();
        gtk_button_set_image(GTK_BUTTON(item),gtk_image_new_from_pixbuf(pix));
        on(item,"clicked",[=] {
            g_object_set_data(G_OBJECT(preview),"selected",GINT_TO_POINTER(1));
            choose(path);
        });
        gtk_grid_attach(GTK_GRID(grid), item, i%5, i/5, 1, 1);
        ++i;
    }
    on(ui["custom_avatar_button"],"clicked",[=] {
        auto path = file_dialog(window,_("select pictures"),true);
        if (!path.empty()) {
            g_object_set_data(G_OBJECT(preview),"selected",GINT_TO_POINTER(1));
            choose(path);
        }
    });
    on(ui["cancel_button"],"clicked",[=] { gtk_widget_destroy(GTK_WIDGET(window)); });
    on(ui["ok_button"],"clicked",[=] {
        if (!selected->empty()) {
            g_autoptr(GdkPixbuf) image = gdk_pixbuf_new_from_file_at_scale(selected->c_str(),1024,1024,TRUE,nullptr);
            if (!image || !act_user_is_loaded(user)) { message(window,_("Cannot load image or account.")); return; }
            int w = gdk_pixbuf_get_width(image), h = gdk_pixbuf_get_height(image), n = std::min(w,h);
            g_autoptr(GdkPixbuf) square = gdk_pixbuf_new_subpixbuf(image,(w-n)/2,(h-n)/2,n,n);
            auto dest = fs::path(g_get_home_dir())/".face";
            g_autofree char *buffer = nullptr;
            gsize length = 0;
            if (!gdk_pixbuf_save_to_buffer(square,&buffer,&length,"png",nullptr,nullptr) ||
                !g_file_set_contents(dest.c_str(),buffer,length,nullptr)) {
                message(window,_("Cannot save picture.")); return;
            }
            act_user_set_icon_file(user,dest.c_str());
        }
        gtk_widget_destroy(GTK_WIDGET(window));
    });
    gtk_widget_show_all(GTK_WIDGET(window));
}
int main(int argc, char **argv)
{
    init(argc,argv);
    g_autoptr(GtkApplication) app = gtk_application_new("org.found.UserFace",G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app,"activate",G_CALLBACK(activate),nullptr);
    return g_application_run(G_APPLICATION(app),argc,argv);
}
