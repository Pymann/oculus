#include <stdlib.h>
#include <time.h>

static void init_dice(void)
{
    srand((unsigned int)time(NULL));
}

static int roll(void)
{
    return (rand() % 6) + 1;
}
