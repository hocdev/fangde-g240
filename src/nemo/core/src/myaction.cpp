#include <cstdio>
#include <cstring>

int main(int argc, char **argv)
{
    std::printf("Running %s\nWith the following arguments:\n", argv[0]);
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], argv[0]) != 0)
            std::puts(argv[i]);
}
