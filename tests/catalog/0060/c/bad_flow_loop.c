int loop_last_index(const int *items, int count)
{
    int last;
    for (int index = 0; index < count; index++) {
        if (items[index] != 0) {
            last = index;
        }
    }
    return last;
}
