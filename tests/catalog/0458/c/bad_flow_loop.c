#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>
#include <unistd.h>

int loop_count_regular(const char *const *names, size_t count)
{
    size_t index;
    int opened = 0;
    for (index = 0U; index < count; ++index) {
        struct stat info;
        if ((lstat(names[index], &info) == 0) && S_ISREG(info.st_mode)) {
            const int handle = open(names[index], O_RDONLY);
            if (handle != -1) {
                ++opened;
                (void)close(handle);
            }
        }
    }
    return opened;
}
