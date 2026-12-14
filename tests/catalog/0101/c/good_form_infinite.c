int infinite_find(const int *items, int count, int wanted)
{
    int index = 0;
    for (;;) {
        if (index >= count) {
            return -1;
        }
        if (items[index] == wanted) {
            return index;
        }
        index++;
    }
}
