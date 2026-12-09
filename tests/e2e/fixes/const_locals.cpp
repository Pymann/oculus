// OC-0260 fixes (tests/run_tests.sh): const before the type, or before the name
// of a pointer declarator.
#include <cstddef>
using Text = const char *;
int twice(int value);
int consume(const int *data, std::size_t size)
{
    int base = twice(3);
    unsigned long wide = 7UL;
    auto guess = base + 1;
    const int *first = data;
    int (*call)(int) = twice;
    Text label = "x";
    std::size_t half = size / 2U;
    int left = 1, right = 2;
    int moved = 0;
    moved += left + right;
    return base + static_cast<int>(wide) + guess + *first + call(1) + (label != nullptr ? 1 : 0) + static_cast<int>(half) + moved;
}
