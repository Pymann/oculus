int range_sum()
{
    int values[5] = { 1, 2, 3, 4, 5 };
    int total = 0;
    for (int value : values) {   /* begin() to end(): end is never read */
        total += value;
    }
    return total;
}
