int copy_pairs(const int *items, int count)
{
    int pairs = 0;
    for (int index = 0; index < count; index++) {
        int next = index;
        next++;
        if (next < count && items[next] == items[index]) {
            pairs++;
        }
    }
    return pairs;
}
