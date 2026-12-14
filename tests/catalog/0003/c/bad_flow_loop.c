static long sum_long(long left, long right)
{
    return left + right;
}

int loop_total(const int *items, int count)
{
    int total = 0;
    for (int index = 0; index < count; index++) {
        total = ((int (*)(int, int))sum_long)(total, items[index]);
    }
    return total;
}
