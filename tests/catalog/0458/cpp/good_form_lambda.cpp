#include <cstdio>
#include <sys/stat.h>

static std::FILE *open_owned(const char *path, uid_t owner)
{
    auto owned = [owner](std::FILE *stream) {
        struct stat info;
        return (fstat(fileno(stream), &info) == 0) && (info.st_uid == owner);
    };
    std::FILE *stream = std::fopen(path, "r");
    if ((stream != nullptr) && !owned(stream)) {
        (void)std::fclose(stream);
        return nullptr;
    }
    return stream;
}
