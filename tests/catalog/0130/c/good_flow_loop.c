int loop_total(void)
{
    int values[4] = { 1, 2, 3, 4 };
    int total = 0;
    for (unsigned int index = 0U; index < sizeof values / sizeof values[0]; index++) {
        total += values[index];
    }
    return total;
}
