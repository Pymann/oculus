static int sum_pair(const int *pair)
{
    return pair[0] + pair[1];
}

static void fill_pair(int *pair, int base)
{
    pair[0] = base;
    pair[1] = base + 1;
}

int helper_pair_total(int base)
{
    int pair[2];
    fill_pair(pair, base);    /* writes through the pointer, does not keep it */
    return sum_pair(pair);
}
