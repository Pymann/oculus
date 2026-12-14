int cond_modified_trim(const int *items, int count)
{
    int limit = count;
    int sum = 0;
    for (int index = 0; index < limit; index++) {
        if (items[index] < 0) {
            limit--;
        }
        sum += items[index];
    }
    return sum;
}
