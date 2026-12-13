#include <math.h>

double alias_slope(double rise, double run)
{
    double ratio = rise / run;
    const double *view = &ratio;
    return asin(*view);
}
