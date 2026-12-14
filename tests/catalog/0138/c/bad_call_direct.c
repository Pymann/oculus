#include <string.h>

void direct_strip_prefix(char *path)
{
    if ((path[0] == '.') && (path[1] == '/')) {
        strcpy(path, path + 2);
    }
}
