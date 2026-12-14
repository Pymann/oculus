int break_first_zero(const int *items, int count)
{
    int index;
    for (index = 0; index < count; index++) {
        if (items[index] == 0) {
            break;
        }
    }
    return index;
}
