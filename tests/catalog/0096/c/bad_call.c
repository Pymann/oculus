#include <stdio.h>

static int calls = 0;

static int record(int value)
{
    calls += 1;
    return value;
}

void show(const int *values, int count)
{
    int index = 0;
    while (index < count) {
        (void)record(values[index++]);
    }
    index = 0;
    while (index < count) {
        (void)printf("%d\n", values[index++]);
    }
}
