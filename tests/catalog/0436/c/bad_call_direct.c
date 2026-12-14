#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>

FILE *direct_open_as_user(const char *path)
{
    if (euidaccess(path, R_OK) != 0) {
        return NULL;
    }
    return fopen(path, "r");
}
