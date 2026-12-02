static int helper(int value)
{
    return value + 1;
}

int api(int value);

int api(int value)
{
    return helper(value);
}
