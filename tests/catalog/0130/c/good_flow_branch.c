int branch_choose(int wide)
{
    int values[4] = { 1, 2, 3, 4 };
    int index = 0;
    if (wide != 0) {
        index = 3;
    }
    return values[index];
}
