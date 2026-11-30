int count_down(int count)
{
    int steps = 0;
    while (count) {
        count--;
        steps++;
    }
    return steps;
}
