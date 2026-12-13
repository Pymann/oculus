int loop_magnitude(void)
{
    double value = 1.0;
    for (int step = 0; step < 40; ++step) {
        value *= 10.0;
    }
    return (int)value;
}
