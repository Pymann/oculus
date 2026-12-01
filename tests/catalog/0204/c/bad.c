#include <string.h>

void clear(void)
{
    char small[8];
    char large[16];
    (void)memcpy(small, large, sizeof large);
    (void)small;
}
