#include <threads.h>

int total;

static void add(int amount)
{
    total += amount;
}

int work(void *argument)
{
    (void)argument;
    add(1);
    return 0;
}
