// Token fixes of `oculus --fix` (tests/run_tests.sh): each marked line holds a
// finding whose fix rewrites one token.
#include <cstddef>

static int twice(int value) { return value * 2; }

using Handler = int (*)(int);

long sizes(int *where)
{
    const long big = 100L;                 // OC-0044
    const float half = 0.5F;               // OC-0044
    const unsigned int mask = 0xFFFFFFFFU;  // OC-0043
    int *const none = nullptr;                // OC-0337
    const Handler fun = &twice;             // OC-0195
    int pair[2] = {1, 2};          // OC-0024
    if (where == nullptr) {                // OC-0337
        return big;
    }
    return big + static_cast<long>(half) + static_cast<long>(mask) + pair[0] + fun(1) + (none == where ? 1L : 0L);
}
