int loop_last_value(const int *items)
{
    int last;
    int index = 0;
    do {
        last = items[index];
        index++;
    } while (index < 4);
    return last;
}
