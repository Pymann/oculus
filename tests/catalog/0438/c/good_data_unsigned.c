#include <math.h>

double unsigned_spread(unsigned int count)
{
    return sqrt((double)count) + log1p((double)count);
}
