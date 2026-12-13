#include <fcntl.h>
#include <string>
#include <sys/stat.h>

template <typename Path>
int open_regular(const Path &path)
{
    struct stat info;
    if ((stat(path.c_str(), &info) != 0) || !S_ISREG(info.st_mode)) {
        return -1;
    }
    return open(path.c_str(), O_RDONLY);
}

int tmpl_open(const std::string &path)
{
    return open_regular(path);
}
