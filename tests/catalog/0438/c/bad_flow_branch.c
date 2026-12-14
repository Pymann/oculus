#include <math.h>

double branch_root(double value, int validate)
{
    if (validate != 0) {
        if (value < 0.0) {
            return 0.0;
        }
    }
    return sqrt(value);
}
