int loop_sum(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; ++index) {
        int step = items[index] * 2;
        sum += items[index];
    }
    return sum;
}
