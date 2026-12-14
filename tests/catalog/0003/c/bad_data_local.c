int local_patch(int value)
{
    const int base = 7;
    *(int *)&base = value;
    return base;
}
