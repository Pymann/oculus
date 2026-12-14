#include <errno.h>
#include <math.h>

int errno_log(double value, double *result)
{
    errno = 0;
    *result = log(value);
    return ((errno == EDOM) || (errno == ERANGE)) ? -1 : 0;
}
