#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>

struct logger {
    FILE *stream;
    int level;
};

void field_log(const char *path)
{
    struct logger log = { NULL, 1 };
    log.stream = fopen(path, "a");
    if (log.stream == NULL) {
        return;
    }
    if (fork() == 0) {
        (void)fprintf(log.stream, "child %d\n", log.level);
        _exit(0);
    }
    (void)fprintf(log.stream, "parent %d\n", log.level);
    (void)fclose(log.stream);
}
