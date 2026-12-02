static int calls;
int scale = 3;
int helper(int value);

[[reproducible]] int twice(int value)
{
    calls++;
    return value * 2;
}

[[unsequenced]] int thrice(int value)
{
    return value * scale;
}

[[reproducible]] int wrapped(int value)
{
    return helper(value);
}
