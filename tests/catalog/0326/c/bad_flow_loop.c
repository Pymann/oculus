int loop_count_set(const int *items, int count)
{
    int found = 0;
    for (int index = 0; index < count; index++) {
        int item = items[index];
        item = item * 2;
        found++;
    }
    return found;
}
