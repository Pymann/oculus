#include <string.h>

int branch_key(const unsigned char *key, int legacy)
{
    static const unsigned char current[4] = { 1U, 2U, 3U, 4U };
    static const unsigned char old[4] = { 9U, 8U, 7U, 6U };
    const unsigned char *expected = current;
    if (legacy != 0) {
        expected = old;
    }
    return memcmp(key, expected, 4U) == 0;
}
