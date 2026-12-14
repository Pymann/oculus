#include <stdlib.h>

static void seed_with(unsigned int seed)
{
    srand(seed);
}

int helper_token(void)
{
    seed_with(31337U);
    return rand();
}
