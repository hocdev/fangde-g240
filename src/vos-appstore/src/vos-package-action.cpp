#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
using Args = std::vector<std::string>;
constexpr char apt[] = "/usr/bin/apt-get";

[[noreturn]] static void execute(const Args &args)
{
    std::vector<const char *> argv;
    for (auto &s : args) argv.push_back(s.c_str());
    argv.push_back(nullptr);
    execv(argv.front(), const_cast<char **>(argv.data()));
    perror(argv.front());
    _exit(127);
}

static int wait_for(pid_t child)
{
    int status;
    if (child < 0) return 1;
    while (waitpid(child, &status, 0) < 0)
        if (errno != EINTR) return 1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

static void null_fd(int fd)
{
    int dev = open("/dev/null", O_RDWR);
    if (dev < 0 || dup2(dev, fd) < 0) _exit(1);
    if (dev != fd) close(dev);
}

static int run(const Args &args, bool quiet = false)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        null_fd(0);
        if (quiet) { null_fd(1); null_fd(2); }
        execute(args);
    }
    return wait_for(pid);
}

static bool lists_available()
{
    std::error_code error;
    for (const auto &file : std::filesystem::directory_iterator("/var/lib/apt/lists", error))
    {
        const auto name = file.path().filename().string();
        for (std::string suffix : {"_Packages", "_Packages.gz", "_Packages.lz4"})
            if (name.size() >= suffix.size() && name.compare(name.size()-suffix.size(), suffix.size(), suffix) == 0)
                return true;
    }
    return false;
}

static int plan(Args args, unsigned long long &bytes)
{
    int fd[2];
    if (pipe(fd) < 0) return 1;
    auto pid = fork();
    if (pid == 0)
    {
        close(fd[0]);
        if (dup2(fd[1], 1) < 0) _exit(1);
        close(fd[1]);
        null_fd(0);
        args.insert(args.begin()+1, "--print-uris");
        execute(args);
    }
    close(fd[1]);
    FILE *input = fdopen(fd[0], "r");
    if (!input) { close(fd[0]); wait_for(pid); return 1; }
    char *line = nullptr;
    size_t cap = 0;
    while (getline(&line, &cap, input) > 0)
    {
        if (line[0] != '\'') continue;
        const char *end = strchr(line+1, '\'');
        if (!end) continue;
        std::istringstream fields(end+1);
        std::string filename;
        unsigned long long size;
        if (fields >> filename >> size) bytes += size;
    }
    free(line);
    fclose(input);
    return wait_for(pid);
}

static void emit(const std::string &message)
{
    std::cout << "VOS-TASK " << message << std::endl;
}

static int download(Args args, unsigned long long bytes)
{
    int fd[2];
    if (pipe(fd) < 0) return 1;
    auto pid = fork();
    if (pid == 0)
    {
        close(fd[0]);
        if (setsid() < 0) _exit(1);
        null_fd(0);
        args.insert(args.begin()+1, {"--download-only", "-o", "APT::Status-Fd=" + std::to_string(fd[1])});
        execute(args);
    }
    close(fd[1]);
    if (pid < 0) { close(fd[0]); return 1; }
    pollfd streams[] = {{0, POLLIN, 0}, {fd[0], POLLIN, 0}};
    std::string pending[2];
    bool paused = false;
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    double percent = 0;
    emit("download");
    int status;
    for (;;)
    {
        auto result = waitpid(pid, &status, WNOHANG);
        if (result == pid)
        {
            if (streams[1].fd >= 0) close(fd[0]);
            return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        }
        if (result < 0 && errno != EINTR) break;
        if (poll(streams, 2, 200) < 0)
        {
            if (errno == EINTR) continue;
            break;
        }
        for (int i = 0; i < 2; ++i)
        {
            if (!streams[i].revents) continue;
            char buf[8192];
            auto n = read(streams[i].fd, buf, sizeof buf);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0)
            {
                if (!i) goto cancelled;
                close(streams[i].fd);
                streams[i].fd = -1;
                continue;
            }
            auto &data = pending[i];
            data.append(buf, n);
            for (size_t pos; (pos = data.find('\n')) != std::string::npos;)
            {
                auto line = data.substr(0, pos);
                data.erase(0, pos+1);
                if (!i)
                {
                    if (line == "pause" && !paused)
                    {
                        kill(-pid, SIGSTOP);
                        paused = true;
                        emit("paused");
                    }
                    else if (line == "resume" && paused)
                    {
                        kill(-pid, SIGCONT);
                        paused = false;
                        previous = Clock::now();
                        emit("download");
                    }
                    continue;
                }
                double current;
                if (paused || sscanf(line.c_str(), "dlstatus:%*[^:]:%lf", &current) != 1 ||
                    !(current >= 0 && current <= 100)) continue;
                auto now = Clock::now();
                double elapsed = std::chrono::duration<double>(now - previous).count();
                if (elapsed < 0.5) continue;
                auto speed = static_cast<unsigned long long>(std::max(0., current-percent)*bytes/(100*elapsed));
                emit("progress " + std::to_string(int(current)) + " " + std::to_string(speed));
                previous = now;
                percent = current;
            }
        }
    }
cancelled:
    if (streams[1].fd >= 0) close(fd[0]);
    if (kill(-pid, SIGTERM) < 0) kill(pid, SIGTERM);
    kill(-pid, SIGCONT);
    wait_for(pid);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    setenv("LC_ALL", "C", 1);
    setenv("DEBIAN_FRONTEND", "noninteractive", 1);
    std::string action = argv[1], package = argv[2];
    bool streaming = action == "prepare-install" || action == "prepare-update";
    if (streaming) action.erase(0, 8);
    constexpr auto valid = "abcdefghijklmnopqrstuvwxyz0123456789+.-";
    if (package.empty() || package.find_first_not_of(valid) != std::string::npos ||
        package.find_first_of("+.-") == 0) return 2;
    if (action == "remove") execute({apt, "-y", "remove", "--", package});
    if (action != "install" && action != "update") return 2;
    if (!lists_available() || run({"/usr/bin/apt-cache", "show", "--", package}, true))
        run({apt, "update"});
    Args args{apt, "-y", "install", "--no-remove"};
    if (action == "update") args.push_back("--only-upgrade");
    args.insert(args.end(), {"--", package});
    if (streaming)
    {
        unsigned long long bytes = 0;
        if (int error = plan(args, bytes)) return error;
        if (download(args, bytes)) return 1;
        emit("apply");
        args.insert(args.begin()+1, "--no-download");
    }
    execute(args);
}
