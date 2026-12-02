static int halve(int value)
{
    return value / 2;
}

static int (*const steps[])(int) = { halve };

int step(int index, int value)
{
    return steps[index](value);
}
