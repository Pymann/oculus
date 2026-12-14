#include <stdlib.h>

int fptr_value(void)
{
    void (*seeder)(unsigned int) = srand;
    seeder(3U);
    return rand();
}
