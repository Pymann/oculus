int sum8(const int values[8]);

int loop_windows(void)
{
    int samples[12] = { 0 };
    int total = 0;
    int start;
    for (start = 0; start < 12; start += 4) {
        total += sum8(&samples[start]);
    }
    return total;
}
