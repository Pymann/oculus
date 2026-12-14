#include <string.h>

void branch_wipe(int full, void (*use)(char *))
{
    char buffer[16];
    size_t size = 8U;
    if (full != 0) {
        size = sizeof buffer;
    }
    (void)memset(buffer, 0, size);
    use(buffer);
}
