#include <math.h>

int floor_percent(double fraction)
{
    if ((fraction < 0.0) || (fraction > 1.0)) {
        return -1;
    }
    return (int)floor(fraction * 100.0);
}
