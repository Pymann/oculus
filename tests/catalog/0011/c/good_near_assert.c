#include <assert.h>

int assert_half(int value)
{
    assert(value >= 0);
    return value / 2;
}
