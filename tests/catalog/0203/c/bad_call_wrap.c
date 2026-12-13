#include <string.h>

static void copy_bytes(void *target, const void *source, size_t size)
{
    (void)memcpy(target, source, size);
}

void wrap_copy(void (*use)(const char *))
{
    char small[8];
    char large[16] = "fifteen chars..";
    copy_bytes(small, large, sizeof large);
    use(small);
}
