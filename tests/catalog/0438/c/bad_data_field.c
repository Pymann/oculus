#include <math.h>

struct vector_pair {
    double cosine;
    double length;
};

double field_angle(const struct vector_pair *pair)
{
    return acos(pair->cosine);
}
