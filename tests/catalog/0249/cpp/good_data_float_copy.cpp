#include <cstring>

void float_copy(float *target, const float *source, int count)
{
    std::memcpy(target, source, sizeof(float) * static_cast<unsigned>(count));
}
