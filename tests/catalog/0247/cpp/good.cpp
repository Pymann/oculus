#include "good_scale.hpp"

int scale(int value)
{
    return value * 2;
}

namespace {
int helper() { return 1; }
}

int main()
{
    return helper() + scale(0);
}
