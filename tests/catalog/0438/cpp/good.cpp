#include <cmath>

double distance(double squared)
{
    return (squared >= 0.0) ? std::sqrt(squared) : 0.0;
}
