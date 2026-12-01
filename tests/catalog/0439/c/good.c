#include <limits.h>

int to_int(double value)
{
    if ((value >= (double)INT_MIN) && (value <= (double)INT_MAX)) {
        return (int)value;
    }
    return 0;
}
