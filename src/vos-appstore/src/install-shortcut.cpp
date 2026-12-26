#include <filesystem>
#include <fstream>
#include <string>
#include <grp.h>
#include <pwd.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
namespace fs = std::filesystem;

static bool inside(const fs::path &home, const fs::path &path)
{
    auto rel = fs::weakly_canonical(path).lexically_relative(home);
    return !rel.empty() && *rel.begin() != "..";
}

static void install(const passwd &account)
{
    // Do all home directory operations with the account's permissions.
    if (setgroups(0, nullptr) || setgid(account.pw_gid) || setuid(account.pw_uid)) return;
    auto home = fs::canonical(account.pw_dir);
    if (home == "/" || home == "/nonexistent" || !fs::is_directory(home)) return;
    auto desktop = home / "Desktop";
    auto dirs = home / ".config/user-dirs.dirs";
    if (fs::is_regular_file(dirs))
    {
        std::ifstream in(dirs);
        for (std::string line; std::getline(in, line);)
        {
            if (line.rfind("XDG_DESKTOP_DIR=", 0) != 0) continue;
            auto value = line.substr(16);
            value.erase(0, value.find_first_not_of(" \t\""));
            value.erase(value.find_last_not_of(" \t\"\r")+1);
            if (value.rfind("$HOME", 0) == 0) value.replace(0,5,home.string());
            if (!value.empty() && inside(home, home/value)) desktop = home/value;
            break;
        }
    }
    if (!inside(home, desktop)) return;
    fs::create_directories(desktop);
    const auto target = desktop / "vos-appstore.desktop";
    if (fs::is_symlink(target)) return;
    if (fs::exists(target))
    {
        if (!fs::is_regular_file(target)) return;
        std::ifstream in(target);
        std::string line;
        bool managed = false;
        while (std::getline(in,line))
            if (line.rfind("Exec=vos-appstore", 0) == 0) managed = true;
        if (!managed) return;
    }
    auto tmp = (desktop/".vos-appstore-XXXXXX").string();
    int fd = mkstemp(tmp.data());
    if (fd < 0) return;
    close(fd);
    std::error_code ec;
    fs::copy_file("/usr/share/applications/vos-appstore.desktop", tmp, fs::copy_options::overwrite_existing, ec);
    if (!ec) fs::permissions(tmp, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec |
                            fs::perms::others_read | fs::perms::others_exec, ec);
    if (!ec) fs::rename(tmp, target, ec);
    if (ec) fs::remove(tmp, ec);
}

int main()
{
    while (auto *account = getpwent())
    {
        if (account->pw_uid < 1000 || account->pw_dir[0] != '/') continue;
        auto pid = fork();
        if (pid == 0)
        {
            try { install(*account); } catch (const fs::filesystem_error &) {}
            _exit(0);
        }
        if (pid > 0) while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
    }
    endpwent();
}
