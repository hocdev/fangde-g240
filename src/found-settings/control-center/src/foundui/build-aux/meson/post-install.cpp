#include <cstdlib>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

static int call(const char *tool, const std::string &dir, bool icons)
{
    auto pid = fork();
    if (pid < 0) return 1;
    if (!pid) {
        if (icons) execlp(tool,tool,"-f","-t",dir.c_str(),nullptr);
        else execlp(tool,tool,dir.c_str(),nullptr);
        _exit(127);
    }
    int status;
    return waitpid(pid,&status,0) == pid && status==0 ? 0 : 1;
}

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    auto dest=getenv("DESTDIR");
    if (dest && *dest) return 0;
    const std::string data=argv[1];
    int status=call("glib-compile-schemas",data+"/glib-2.0/schemas",false);
    return call("gtk-update-icon-cache",data+"/icons/hicolor",true) | status;
}
