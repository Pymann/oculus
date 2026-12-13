int loop_sum(void)
{
    int values[4] = { 1, 2, 3, 4 };
    int total = 0;
    for (int index = 0; index <= 4; index++) {
        total += values[index];   /* last pass reads values[4] */
    }
    return total;
}
