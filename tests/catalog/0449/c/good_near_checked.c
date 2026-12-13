#include <stdint.h>
#include <stdlib.h>

struct checked_sample {
    double time;
    double level;
};

struct checked_sample *checked_samples(size_t count)
{
    struct checked_sample *samples;
    if ((count == 0U) || (count > (SIZE_MAX / sizeof *samples))) {
        return NULL;
    }
    samples = malloc(count * sizeof *samples);
    return samples;
}
