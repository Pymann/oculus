#include <math.h>

static double signal_level;

void global_set_level(double level)
{
    signal_level = level;
}

double global_level_db(void)
{
    return 20.0 * log10(signal_level);
}
