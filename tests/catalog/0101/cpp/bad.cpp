int skip_every_other(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; index = index * 2 + 1) {
        sum += items[index];
    }
    return sum;
}
