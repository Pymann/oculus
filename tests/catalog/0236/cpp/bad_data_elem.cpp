void fill_table(int seed)
{
    int table[8];
    for (int index = 0; index < 8; ++index) {
        table[index] = seed * index;
    }
}
