#include <cstdio>
#include <string>
#include <sys/stat.h>

std::FILE *local_open_cache(const std::string &directory)
{
    const std::string path = directory + "/cache.bin";
    struct stat info;
    if ((lstat(path.c_str(), &info) == 0) && S_ISLNK(info.st_mode)) {
        return nullptr;
    }
    return std::fopen(path.c_str(), "wb");
}
