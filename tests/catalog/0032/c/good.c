static int total(void)
{
    return 0;
}

static int add(int value)
{
    int doubled = value * 2;
    return doubled + total();
}
