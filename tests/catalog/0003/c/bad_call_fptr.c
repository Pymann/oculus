#include <stdio.h>

static void print_ratio(double ratio)
{
    printf("%f\n", ratio);
}

void fptr_report(int count)
{
    void (*show)(int) = (void (*)(int))print_ratio;
    show(count);
}
