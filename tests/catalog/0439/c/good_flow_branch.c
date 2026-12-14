long long branch_ticks(int wide)
{
    double ticks = 1000.0;
    if (wide != 0) {
        ticks = 1e15;
        return (long long)ticks;
    }
    return (int)ticks;
}
