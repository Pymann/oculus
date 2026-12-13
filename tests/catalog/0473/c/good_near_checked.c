#include <string.h>

int checked_save(const char *text, void (*show)(const char *))
{
    char buffer[32];
    if (strlen(text) >= sizeof buffer) {
        return -1;
    }
    (void)strcpy(buffer, text);
    show(buffer);
    return 0;
}
