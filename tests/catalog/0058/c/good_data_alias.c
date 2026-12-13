void alias_zero(int *items, int count)
{
    int *cursor = items;
    for (int index = 0; index < count; index++) {
        *cursor = 0;
        cursor++;
    }
}
