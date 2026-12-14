// A C++ assert (`static_cast<bool>(x) ? void(0) : __assert_fail(...)`) ends the
// paths on which its condition fails, as in C.
#include <cassert>

unsigned long long lowest_set(int count, const int *orders)
{
    unsigned long long mask = 0;
    int best = -1;
    for (int index = 0; index < count; index++) {
        if (orders[index] != -1) {
            best = index;
        }
    }
    assert(best != -1);
    mask |= (1ULL << best);
    return mask;
}

int checked_ratio(int total, int parts)
{
    int divisor = 0;
    if (parts > 0) {
        divisor = parts;
    }
    assert(divisor != 0);
    return total / divisor;
}
