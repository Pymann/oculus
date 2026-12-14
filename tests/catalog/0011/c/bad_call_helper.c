static int square(int value)
{
    return value * value;
}

int helper_square(int value)
{
    square(value);
    return value;
}
