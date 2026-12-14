void pointer_clear(int *items, int count)
{
    int *first = items;
    for (int index = 0; index < count; ++index) {
        first[index] = 0;   // modifies the elements, not the pointer
    }
}
