#include <cmath>

template <typename T>
T inverse_cosine(T value)
{
    return std::acos(value);
}

double tmpl_angle(double cosine)
{
    return inverse_cosine(cosine);
}
