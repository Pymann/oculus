#include <threads.h>

static tss_t context;

void *current(void)
{
    return tss_get(context);
}

int main(void)
{
    return (current() == NULL) ? 0 : 1;
}
