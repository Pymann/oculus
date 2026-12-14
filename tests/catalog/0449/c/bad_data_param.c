#include <stdlib.h>

struct param_sample {
    double time;
    double level;
};

struct param_sample *param_samples(size_t count)
{
    return malloc(count * sizeof(struct param_sample));
}
