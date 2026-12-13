int local_literal_first(int seed)
{
    const int *values;
    {
        values = (const int[]){ seed, seed + 1, seed + 2 };
    }
    return values[0];
}
