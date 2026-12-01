#include <cstdint>

double casts(std::int64_t big, int count)
{
    double wide = static_cast<double>(big);
    float part = (float)count;
    return wide + part + double(count);
}
