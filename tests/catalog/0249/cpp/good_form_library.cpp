#include <cmath>

int library_exponent(double value)
{
    int exponent = 0;
    double fraction = std::frexp(value, &exponent);
    return std::signbit(fraction) ? -exponent : exponent;
}
