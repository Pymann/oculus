void for_clear_backwards(int *items, unsigned count)
{
    for (unsigned index = count - 1u; index >= 0u; index--) {
        items[index] = 0;
        if (index == 0u) {
            break;
        }
    }
}
