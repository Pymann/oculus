static void set_default(int *target)
{
    *target = 42;
}

int helper_default(void)
{
    int value;
    set_default(&value);
    return value;
}
