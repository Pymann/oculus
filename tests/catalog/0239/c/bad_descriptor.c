#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

void save(const char *path, const char *text)
{
    int handle = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    (void)write(handle, text, strlen(text));
    (void)close(handle);
}
