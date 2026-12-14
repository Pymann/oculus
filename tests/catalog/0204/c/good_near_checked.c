#include <string.h>

int checked_load(const unsigned char *source, size_t size, void (*use)(unsigned char *))
{
    unsigned char buffer[16];
    if (size > sizeof buffer) {
        return -1;
    }
    (void)memcpy(buffer, source, size);
    use(buffer);
    return 0;
}
