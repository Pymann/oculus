#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static FILE *open_report(void)
{
    struct stat info;
    int handle;
    const char *name = getenv("REPORT_FILE");
    if (name == NULL) {
        return NULL;
    }
    handle = open(name, O_RDONLY | O_NONBLOCK);
    if (handle == -1) {
        return NULL;
    }
    if ((fstat(handle, &info) != 0) || !S_ISREG(info.st_mode)) {
        (void)close(handle);
        return NULL;
    }
    return fdopen(handle, "r");
}
