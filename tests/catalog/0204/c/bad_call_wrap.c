#include <string.h>

static void wipe(void *target, size_t size)
{
    (void)memset(target, 0, size);
}

void wrap_wipe(void (*use)(char *))
{
    char secret[16];
    char record[40];
    use(secret);
    use(record);
    wipe(secret, sizeof record);
}
