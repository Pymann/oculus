#include <stdint.h>

int32_t signed_view(void)
{
    uint32_t big = 3000000000U;
    return (int32_t)big;
}
