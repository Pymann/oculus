int cond_side_fill(int *items, int count, int budget)
{
    int index;
    for (index = 0; --budget > 0 && index < count; index++) {
        items[index] = budget;
    }
    return index;
}
