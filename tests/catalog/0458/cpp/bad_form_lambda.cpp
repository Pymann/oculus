#include <cstdio>
#include <sys/stat.h>

std::FILE *lambda_open(const char *path)
{
    auto is_link = [](const char *name) {
        struct stat info;
        return (lstat(name, &info) == 0) && S_ISLNK(info.st_mode);
    };
    if (is_link(path)) {
        return nullptr;
    }
    return std::fopen(path, "w");
}
