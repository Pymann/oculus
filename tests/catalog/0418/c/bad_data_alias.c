static int alias_total;

[[reproducible]] int alias_add(int value)
{
    int *where = &alias_total;
    *where += value;
    return value;
}
