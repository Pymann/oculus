int loop_digit_sum(int value)
{
    int sum = 0;
    int divisor;
    for (divisor = 1; divisor <= 1000; divisor *= 10) {
        sum += (value / divisor) % 10;
    }
    return sum;
}
