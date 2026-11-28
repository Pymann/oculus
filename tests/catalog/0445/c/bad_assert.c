#include <assert.h>

int mean(int sum, int count)
{
    assert(count != 0);   /* gone with NDEBUG: not a check */
    return sum / count;
}
