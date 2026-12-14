#include <stdlib.h>

struct generator_config {
    unsigned int seed;
    int range;
};

static const struct generator_config defaults = { 2024U, 100 };

int field_sample(void)
{
    srand(defaults.seed);
    return rand() % defaults.range;
}
