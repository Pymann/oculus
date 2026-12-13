#include <string.h>

#define MACRO_BUFFER_SIZE 32U

void macro_clear(void (*use)(char *))
{
    char buffer[16];
    (void)memset(buffer, 0, MACRO_BUFFER_SIZE);
    use(buffer);
}
