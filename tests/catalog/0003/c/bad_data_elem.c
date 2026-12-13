static const int elem_table[4] = { 1, 2, 4, 8 };

void elem_patch(int slot, int value)
{
    int *writable = (int *)elem_table;
    if (slot >= 0 && slot < 4) {
        writable[slot] = value;
    }
}
