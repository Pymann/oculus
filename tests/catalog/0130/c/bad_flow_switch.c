int switch_lookup(int kind)
{
    static const int table[3] = { 10, 20, 30 };
    int slot;
    switch (kind) {
    case 0:
        slot = 0;
        break;
    case 1:
        slot = 2;
        break;
    default:
        slot = 3;
        break;
    }
    return table[slot];
}
