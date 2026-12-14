struct limits {
    int low;
    int high;
};

int field_low(int input)
{
    struct limits range;
    range.low = input - 1;
    range.high = input + 1;
    return range.low;
}
