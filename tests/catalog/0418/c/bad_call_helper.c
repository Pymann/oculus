static int helper_offset(int value)
{
    return value + 7;
}

[[unsequenced]] int helper_shift(int value)
{
    return helper_offset(value) * 2;
}
