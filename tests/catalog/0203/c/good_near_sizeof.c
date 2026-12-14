#include <string.h>

void sizeof_copy(const char *source, void (*show)(const char *))
{
    char buffer[12];
    (void)memset(buffer, 0, sizeof buffer);
    (void)strncpy(buffer, source, sizeof buffer - 1U);
    buffer[sizeof buffer - 1U] = '\0';
    show(buffer);
}
