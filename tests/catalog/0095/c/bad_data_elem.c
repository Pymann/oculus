void elem_shift(int *items, int count)
{
    int index = 0;
    while (index < count - 1) {
        items[index] = ++index;
    }
}
