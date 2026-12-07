#include <stdint.h>

static const unsigned long table[2] = {0x4C11DB70L, 0x9823B6E0L};

int too_many(uint64_t count, uint64_t size)
{
    long long big = 5000000000L;
    unsigned long long wide = 0x123456789L;
    return (SIZE_MAX / size < count) || big < 0 || wide == 0 || table[0] == 0;
}
