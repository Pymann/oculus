#include <string.h>

void alias_tail(void (*use)(char *))
{
    char buffer[10];
    char *tail = buffer + 2;
    (void)memset(tail, ' ', 10U);
    use(buffer);
}
