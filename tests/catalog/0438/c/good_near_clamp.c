#include <math.h>

double clamp_angle(double cosine)
{
    return acos(fmax(-1.0, fmin(1.0, cosine)));
}
