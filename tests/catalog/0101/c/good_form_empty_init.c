int empty_init_rest(const int *items, int count, int start)
{
    int sum = 0;
    int index = start;
    for (; index < count; index++) {
        sum += items[index];
    }
    return sum;
}
