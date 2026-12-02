int inside(const int *values, const int *item)
{
    return (item >= values) && (item < values + 8);
}

int call(void)
{
    int values[8] = { 0 };
    return inside(values, &values[3]);
}
