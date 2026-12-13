int branch_pick(int wide)
{
    int values[4] = { 1, 2, 3, 4 };
    int index = 1;
    if (wide != 0) {
        index = 6;
    }
    return values[index];
}
