static int third(const int *values)
{
    return values[2];
}

static long length(const char *start, const char *end)
{
    return end - start;
}

static int sum(const int *values, int count)
{
    int total = 0;
    for (int index = 0; index < count; index++) {
        total += values[index];
    }
    return total;
}
