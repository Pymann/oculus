#include <string.h>

void branch_clear(int wide, void (*use)(char *))
{
    char buffer[16];
    size_t size = 8U;
    if (wide != 0) {
        size = 32U;
    }
    (void)memset(buffer, 0, size);
    use(buffer);
}
