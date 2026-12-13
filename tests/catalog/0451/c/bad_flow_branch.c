#include <stdlib.h>

int branch_noise(int quick)
{
    unsigned int seed = 5U;
    if (quick != 0) {
        seed = 6U;
    }
    srand(seed);
    return rand();
}
