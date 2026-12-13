int elem_weighted(int total, unsigned int slot)
{
    static const int weights[4] = { 1, 2, 0, 3 };
    return total / weights[slot & 3U];
}
