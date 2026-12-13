#include <string.h>

static double global_history[16];

void global_push(double sample)
{
    (void)memcpy(&global_history[1], &global_history[0], 15U * sizeof global_history[0]);
    global_history[0] = sample;
}
