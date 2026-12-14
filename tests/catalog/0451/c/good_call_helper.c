#include <stdlib.h>
#include <time.h>

static void seed_generator(void)
{
    srand((unsigned int)time(NULL));
}

int helper_roll(void)
{
    static int seeded = 0;
    if (seeded == 0) {
        seed_generator();
        seeded = 1;
    }
    return (rand() % 6) + 1;
}
