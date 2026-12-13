int branch_share(int total, int mode)
{
    int divisor = 0;
    if (mode == 1) {
        divisor = 4;
    }
    return total / divisor;
}
