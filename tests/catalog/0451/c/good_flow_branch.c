#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void seed_from_device(void)
{
    unsigned int seed = 0U;
    FILE *source = fopen("/dev/urandom", "rb");
    if ((source != NULL) && (fread(&seed, sizeof seed, 1U, source) == 1U)) {
        srand(seed);
    } else {
        srand((unsigned int)time(NULL));
    }
    if (source != NULL) {
        (void)fclose(source);
    }
}
