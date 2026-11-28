static int find(const int *items, int count, int wanted)
{
    int index = 0;
    int result = -1;
    while (index < count) {
        if (items[index] == wanted) {
            goto found;
        }
        index++;
    }
    goto done;
found:
    result = index;
done:
    return result;
}
