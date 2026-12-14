int loop_squares(void)
{
    int total = 0;
    int index;
    for (index = 0; index < 10; ++index) {
        total += index * index;
    }
    return total;
}
