#include <cstdio>
#include <unistd.h>

template <int Mode>
std::FILE *open_checked(const char *path, const char *how)
{
    if (access(path, Mode) != 0) {
        return nullptr;
    }
    return std::fopen(path, how);
}

std::FILE *tmpl_open(const char *path)
{
    return open_checked<W_OK>(path, "a");
}
