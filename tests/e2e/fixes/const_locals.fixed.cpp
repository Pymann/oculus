// OC-0260 fixes (tests/run_tests.sh): const before the type, or before the name
// of a pointer declarator.
#include <cstddef>
using Text = const char *;
int twice(int value);
int consume(const int *data, std::size_t size)
{
    const int base = twice(3);
    const unsigned long wide = 7UL;
    const auto guess = base + 1;
    const int *const first = data;
    int (*const call)(int) = &twice;
    const Text label = "x";
    const std::size_t half = size / 2U;
    int left = 1, right = 2;
    int moved = 0;
    moved += left + right;
    return base + static_cast<int>(wide) + guess + *first + call(1) + (label != nullptr ? 1 : 0) + static_cast<int>(half) + moved;
}
