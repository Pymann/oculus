#include <string.h>

int early_load(const unsigned char *source, size_t size, void (*use)(unsigned char *))
{
    unsigned char buffer[16];
    if (size > 32U) {   /* limit of an older, larger buffer */
        return -1;
    }
    (void)memcpy(buffer, source, size);
    use(buffer);
    return 0;
}
