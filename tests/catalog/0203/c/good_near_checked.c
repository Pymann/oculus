#include <string.h>

int checked_store(const char *source, void (*show)(const char *))
{
    char buffer[16];
    if (strlen(source) >= sizeof buffer) {
        return -1;
    }
    (void)strcpy(buffer, source);
    show(buffer);
    return 0;
}
