#include "tools.hpp"
#include <json-glib/json-glib.h>
#include <getopt.h>

static const char *text(JsonNode *node)
{
    return node && json_node_get_value_type(node)==G_TYPE_STRING ? json_node_get_string(node) : "";
}

static void extract(JsonNode *node, const string &location, std::ostringstream &output)
{
    if (!node || !JSON_NODE_HOLDS_OBJECT(node)) return;
    auto obj = json_node_get_object(node);
    g_autoptr(GList) keys = json_object_get_members(obj);
    for (auto i=keys; i; i=i->next) {
        string key = static_cast<char *>(i->data);
        auto child = json_object_get_member(obj,key.c_str());
        auto write = [&](const char *value) {
            if (!value || !*value) return;
            g_autofree char *quoted = g_strescape(value, nullptr);
            string comment = location + "->" + key;
            std::replace(comment.begin(),comment.end(),'\n',' ');
            output << "// " << comment << "\n_(\"" << quoted << "\");\n";
        };
        if (key=="description" || key=="tooltip" || key=="units") write(text(child));
        if (key=="options" && JSON_NODE_HOLDS_OBJECT(child)) {
            auto options = json_node_get_object(child);
            g_autoptr(GList) names = json_object_get_members(options);
            for (auto item=names;item;item=item->next) {
                auto option = static_cast<char *>(item->data);
                if (!g_str_equal(text(json_object_get_member(options,option)),"custom")) write(option);
            }
        }
        extract(child,location+"->"+key,output);
    }
}

static int translations(bool install)
{
    g_autoptr(JsonParser) parser = json_parser_new();
    if (!json_parser_load_from_file(parser,"metadata.json",nullptr)) return 1;
    auto node = json_parser_get_root(parser);
    if (!node || !JSON_NODE_HOLDS_OBJECT(node)) return 1;
    string uuid = text(json_object_get_member(json_node_get_object(node),"uuid"));
    if (uuid.empty() || uuid.find('/')!=string::npos) return 1;
    auto base = fs::path(g_get_user_data_dir())/"locale";
    if (install && fs::is_directory("po")) {
        for (auto &entry:fs::recursive_directory_iterator("po")) {
            auto path = entry.path();
            if (path.extension()!=".po" || !entry.is_regular_file()) continue;
            auto locale = path.stem();
            if (locale=="." || locale=="..") return 1;
            auto dir = base/locale/"LC_MESSAGES";
            fs::create_directories(dir);
            if (!run({"msgfmt","-c",path,"-o",dir/(uuid+".mo")})) return 1;
        }
    } else if (!install && fs::is_directory(base)) {
        for (auto &entry:fs::directory_iterator(base)) {
            auto dir = entry.path()/"LC_MESSAGES";
            if (entry.is_symlink() || fs::is_symlink(dir) || !fs::is_directory(dir)) continue;
            if (fs::remove(dir/(uuid+".mo")) && fs::is_empty(dir)) {
                fs::remove(dir);
                if (fs::is_empty(entry.path())) fs::remove(entry.path());
            }
        }
    }
    return 0;
}

int main(int argc,char **argv) try
{
    option opts[] = {{"js",0,nullptr,'j'},{"install",0,nullptr,'i'},
                     {"remove",0,nullptr,'r'},{"help",0,nullptr,'h'},{}};
    bool js = false;
    int c;
    while ((c=getopt_long(argc,argv,"jsirh",opts,nullptr))!=-1) {
        if (c=='i' || c=='r') return translations(c=='i');
        if (c=='j' || c=='s') js = true;
        else { std::cout << "found-json-makepot [-j] NAME | -i | -r\n"; return c=='h'?0:2; }
    }
    if (optind==argc) return 2;
    fs::path dest(argv[optind]);
    if (dest.extension()!=".pot") dest += ".pot";
    std::ostringstream data;
    g_autoptr(JsonParser) parser = json_parser_new();
    for (auto &e:fs::recursive_directory_iterator(fs::current_path())) {
        if (e.path().filename()!="settings-schema.json") continue;
        if (!json_parser_load_from_file(parser,e.path().c_str(),nullptr)) {
            std::cerr << "Invalid JSON: " << e.path() << '\n';
            return 1;
        }
        extract(json_parser_get_root(parser),e.path().parent_path().filename().string()+"->settings-schema.json",data);
    }
    g_autofree char *tmp = nullptr;
    int fd = g_file_open_tmp("found-pot-XXXXXX",&tmp,nullptr);
    if (fd<0) return 1;
    close(fd);
    Strings args{"xgettext","--language=C","--keyword=_","--from-code=UTF-8",
                 "--add-comments","--no-location","--force-po","--output="+dest.string()};
    if (fs::exists(dest) && fs::file_size(dest)) args.push_back("--join-existing");
    args.push_back(tmp);
    if (js) for (auto &entry : fs::directory_iterator("."))
        if (entry.path().extension()==".js") args.push_back(entry.path());
    bool ok = save_file(tmp,data.str()) && run(args);
    unlink(tmp);
    return ok ? 0 : 1;
} catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
