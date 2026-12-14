int alias_skip_zeros(const int *items, int count)
{
    int found = 0;
    int index;
    int *cursor = &index;
    for (index = 0; index < count; index++) {
        if (items[index] == 0) {
            (*cursor)++;
        }
        found++;
    }
    return found;
}
