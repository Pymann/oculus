int ref_skip(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; index++) {
        int &position = index;
        if (items[index] < 0) {
            position++;
        }
        sum += items[index];
    }
    return sum;
}
