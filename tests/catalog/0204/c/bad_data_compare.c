#include <string.h>

int compare_keys(void)
{
    static const unsigned char short_key[4] = { 1, 2, 3, 4 };
    static const unsigned char long_key[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    return memcmp(short_key, long_key, sizeof long_key);
}
