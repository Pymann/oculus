int loop_total(const int *items, int size)
{
    int total = 0;
    for (int index = 0; index < size; index++) {
        total + items[index];
    }
    return total;
}
