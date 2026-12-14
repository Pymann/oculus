static int early_last;

[[reproducible]] int early_half(int value)
{
    if (value == 0) {
        return 0;
    }
    early_last = value;
    return value / 2;
}
