#include <stdio.h>
#include <unistd.h>

#define FILE_EXISTS(path) (access((path), F_OK) == 0)

FILE *macro_create(const char *path)
{
    if (FILE_EXISTS(path)) {
        return NULL;
    }
    return fopen(path, "w");
}
