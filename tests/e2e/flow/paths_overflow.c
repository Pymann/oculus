/* OC-0444 on the path engine: a signed int operation whose operands are numbers
   on a path and whose result does not fit.  Other paths, wide types and unknown
   operands are fine. */
#include <limits.h>

int branch_top(int flag)
{
    int value = 10;
    if (flag != 0) {
        value = INT_MAX - 1;
    }
    return value + 2;
}

int compound_low(void)
{
    int total = INT_MIN + 3;
    total -= 4;
    return total;
}

int product(int flag)
{
    int side = 3;
    int other = 7;
    if (flag > 0) {
        side = 50000;
        other = 50000;
    }
    return side * other;
}

int negated(int flag)
{
    int lowest = 0;
    if (flag < 0) {
        lowest = INT_MIN;
    }
    return -lowest;
}

int reversed(void)
{
    int step = INT_MAX;
    return -2 - step;
}

int guarded(int flag)
{
    int value = INT_MAX;
    if (flag != 0) {
        value = 0;
    }
    if (flag != 0) {
        return value + 1;
    }
    return value;
}

long long wide(void)
{
    long long value = INT_MAX;
    return value + 1;
}

int unknown(int input)
{
    return input + 1;
}

static int add_helper(int left, int right)
{
    return left + right;
}

int helper_top(void)
{
    return add_helper(INT_MAX, 1);
}

int helper_fine(void)
{
    return add_helper(INT_MAX - 1, 1);
}

static int index_helper(int position)
{
    static const int table[3] = { 1, 2, 3 };
    return table[position];
}

int helper_index(void)
{
    return index_helper(3);
}
