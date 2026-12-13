#include <stddef.h>
#include <string.h>

int loop_probe(void)
{
    int total = 0;
    size_t length;
    for (length = 1U; length <= 8192U; length *= 2U) {
        char block[length];
        (void)memset(block, 1, length);
        total += block[length - 1U];
    }
    return total;
}
