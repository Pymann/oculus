#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static int open_regular(const char *path)
{
    auto is_regular = [](int handle) {
        struct stat info;
        return (fstat(handle, &info) == 0) && S_ISREG(info.st_mode);
    };
    const int handle = open(path, O_RDONLY);
    if ((handle != -1) && !is_regular(handle)) {
        (void)close(handle);
        return -1;
    }
    return handle;
}
