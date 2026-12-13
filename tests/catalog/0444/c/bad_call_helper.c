#include <limits.h>

static int helper_add(int left, int right)
{
    return left + right;
}

int helper_past_top(void)
{
    return helper_add(INT_MAX, 1);
}
