int loop_sum(const int *items, int count)
{
    int limit = count / 2;
    int sum = 0;
    for (int index = 0; index < limit; ++index) {
        sum += items[index];
    }
    return sum;
}
