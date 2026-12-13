#include <math.h>

double xfile_gap(double left, double right);

double xfile_spread(double left, double right)
{
    return sqrt(xfile_gap(left, right));
}
