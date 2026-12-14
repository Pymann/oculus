static int count_positive(const int *items, int count)
{
    int found = 0;
    for (int index = 0; index < count; index++) {
        found += (items[index] > 0);
    }
    return found;
}

int helper_positive(int *items, int count)
{
    return count_positive(items, count);
}
