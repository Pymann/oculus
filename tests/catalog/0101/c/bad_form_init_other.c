int init_other_sum(const int *items, int count)
{
    int sum;
    int index = 0;
    for (sum = 0; index < count; index++) {
        sum += items[index];
    }
    return sum;
}
