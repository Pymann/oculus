#include <cstddef>

std::ptrdiff_t plain_gap()
{
    int first[4] = {};
    int second[4] = {};
    return second - first;
}
