#include <stdint.h>

double forms(int64_t big, uint32_t count, float scale)
{
    double wide = big;
    float part = scale * count;
    return wide + part;
}
