#include <math.h>

double local_distance(double total, double used)
{
    const double rest = total - used;
    return sqrt(rest);
}
