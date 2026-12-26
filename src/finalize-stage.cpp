#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
namespace fs = std::filesystem;

static void strip_batch(std::vector<fs::path> &files)
{
    if (files.empty()) return;
    std::vector<const char *> args{"strip", "--strip-unneeded", "--"};
    for (const auto &file : files) args.push_back(file.c_str());
    args.push_back(nullptr);
    auto pid = fork();
    if (pid < 0) throw std::system_error(errno, std::generic_category(), "fork");
    if (!pid)
    {
        execvp("strip", const_cast<char **>(args.data()));
        _exit(127);
    }
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) throw std::system_error(errno, std::generic_category(), "waitpid");
    if (status && files.size() > 1)
        for (const auto &file : files)
        {
            std::vector<fs::path> one{file};
            strip_batch(one);
        }
    files.clear();
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    std::vector<fs::path> files;
    const fs::path root(argv[1]);
    for (fs::recursive_directory_iterator it(root), end; it != end; ++it)
    {
        const auto &path = it->path();
        if (path == root / "DEBIAN") { it.disable_recursion_pending(); continue; }
        if (!fs::is_regular_file(it->symlink_status())) continue;
        std::ifstream input(path, std::ios::binary);
        char magic[4]{};
        input.read(magic, 4);
        const bool elf = std::string(magic, 4) == "\177ELF";
        if (elf) files.push_back(path);
        auto name = path.filename().string();
        if ((magic[0] == '#' && magic[1] == '!') ||
            (elf && path.extension() != ".so" && name.find(".so.") == std::string::npos))
            if (chmod(path.c_str(), 0755)) { perror(path.c_str()); return 1; }
        if (files.size() == 64) strip_batch(files);
    }
    strip_batch(files);
}
