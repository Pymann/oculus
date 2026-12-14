#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

FILE *early_open_config(const char *path)
{
    if (access(path, R_OK) != 0) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    return fopen(path, "r");
}
