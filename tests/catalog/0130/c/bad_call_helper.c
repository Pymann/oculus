static int read_at(const int *values, int index)
{
    return values[index];
}

int helper_last(void)
{
    int values[4] = { 1, 2, 3, 4 };
    return read_at(values, 4);
}
