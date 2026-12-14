static const int const_table[4] = {1, 10, 100, 1000};

[[unsequenced]] int const_power(int exponent)
{
    return const_table[exponent & 3];
}
