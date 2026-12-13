#include <stdlib.h>

static const unsigned int level_seeds[3] = { 11U, 22U, 33U };

int elem_level_value(unsigned int level)
{
    if (level >= 3U) {
        return -1;
    }
    srand(level_seeds[level]);
    return rand();
}
