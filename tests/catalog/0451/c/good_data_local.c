#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static void seed_from_process(void)
{
    const unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)getpid();
    srand(seed);
}
