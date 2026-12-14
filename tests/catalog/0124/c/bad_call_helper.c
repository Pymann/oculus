static int average8(const int values[8])
{
    int total = 0;
    int index;
    for (index = 0; index < 8; index++) {
        total += values[index];
    }
    return total / 8;
}

int helper_average(void)
{
    int readings[3] = { 4, 5, 6 };
    return average8(readings);
}
