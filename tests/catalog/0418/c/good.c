static const int factor = 2;

[[unsequenced]] int twice(int value)
{
    return value * factor;
}

[[reproducible]] int add_twice(int *total, int value)
{
    *total += twice(value);   /* through its argument; twice claims more */
    return *total;
}
