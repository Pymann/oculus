#include <math.h>

double distance(double squared)
{
    return (squared >= 0.0) ? sqrt(squared) : 0.0;
}

double two(void)
{
    return log(exp(2.0));
}
