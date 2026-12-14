static int square(int value)
{
    return value * value;
}

void report_square(int value)
{
    int result = square(value);
    result += 1;
}
