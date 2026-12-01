#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void report(const char *path)
{
    FILE *log = fopen(path, "a");
    if (log == NULL) {
        return;
    }
    pid_t child = fork();
    if (child != 0) {
        (void)fputs("parent\n", log);
    } else {
        (void)fputs("child\n", log);
        exit(0);
    }
    (void)fclose(log);
}
