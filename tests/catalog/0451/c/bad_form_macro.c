#include <stdlib.h>

#define RANDOM_SEED 1234U

int macro_pick(int count)
{
    srand(RANDOM_SEED);
    return rand() % count;
}
