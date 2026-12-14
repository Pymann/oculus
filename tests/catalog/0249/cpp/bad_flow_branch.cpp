#include <cstdint>

union Number {
    float real;
    std::int32_t whole;
};

int branch_compare(float left, float right, bool exact)
{
    if (exact) {
        Number a;
        Number b;
        a.real = left;
        b.real = right;
        return a.whole == b.whole ? 0 : 1;
    }
    return left == right ? 0 : 1;
}
