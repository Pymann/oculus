#include <stddef.h>
#include <string.h>

int clamp_fill(size_t requested)
{
    size_t length = (requested < 512U) ? requested : 512U;
    if (length == 0U) {
        length = 1U;
    }
    char area[length];
    (void)memset(area, 0, length);
    return area[0];
}
