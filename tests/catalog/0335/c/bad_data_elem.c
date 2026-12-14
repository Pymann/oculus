int elem_third(int base)
{
    const int *items;
    {
        int table[4];
        for (int index = 0; index < 4; index++) {
            table[index] = base * index;
        }
        items = table;
    }
    return items[2];
}
