#include <algorithm>
#include <cmath>

double clamp_angle(double cosine)
{
    return std::acos(std::clamp(cosine, -1.0, 1.0));
}
