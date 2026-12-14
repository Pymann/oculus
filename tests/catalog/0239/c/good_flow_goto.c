#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

int goto_write(const char *path, const char *text)
{
    int result = -1;
    int handle = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (handle < 0) {
        goto out;
    }
    if (write(handle, text, strlen(text)) >= 0) {
        result = 0;
    }
    if (close(handle) != 0) {
        result = -1;
    }
out:
    return result;
}
