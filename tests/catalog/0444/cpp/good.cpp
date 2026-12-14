#include <cstdint>
#include <limits>

std::int64_t widened_next()
{
    int top = std::numeric_limits<int>::max();
    return static_cast<std::int64_t>(top) + 1;
}
