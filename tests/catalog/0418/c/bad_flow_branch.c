[[reproducible]] int branch_abs(int value)
{
    static int negatives;
    if (value < 0) {
        negatives++;
        return -value;
    }
    return value;
}
