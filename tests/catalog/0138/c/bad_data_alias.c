#include <string.h>

void alias_compact(char buffer[16])
{
    const char *tail = buffer + 2;
    (void)memcpy(buffer, tail, 8U);
}
