int loop_changes(const int *items, int count)
{
    int previous = -1;
    int changes = 0;
    for (int index = 0; index < count; index++) {
        if (items[index] != previous) {
            changes++;
        }
        previous = items[index];   /* read in the next iteration */
    }
    return changes;
}
