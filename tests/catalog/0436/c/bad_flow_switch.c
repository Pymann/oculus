#include <stdio.h>
#include <unistd.h>

FILE *switch_open(const char *path)
{
    switch (access(path, F_OK)) {
    case 0:
        return fopen(path, "r");
    default:
        return NULL;
    }
}
