#include <stdio.h>
#include <unistd.h>

static FILE *open_with_warning(const char *path)
{
    if (access(path, W_OK) != 0) {
        (void)fprintf(stderr, "warning: %s may not be writable\n", path);
    }
    return fopen(path, "a");
}
