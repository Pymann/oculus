#include <math.h>

double length(double x, double y)
{
    return sqrt(x * x + y * y);
}

double root(double p, double q)
{
    double d = q * q + 4.0 * p;
    if (d < 0.0) {
        return sqrt(-p);
    }
    return sqrt(d);
}

double growth(double rate)
{
    return log(1.0 + exp(rate));
}
