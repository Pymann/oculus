#include <string.h>

void early_store(const char *source, void (*show)(const char *))
{
    char buffer[16];
    size_t length = strlen(source);
    if (length > sizeof buffer) {   /* lets length == 16 through */
        return;
    }
    (void)memcpy(buffer, source, length + 1U);
    show(buffer);
}
