#include <stdint.h>

int64_t seconds(int minutes, int hours)
{
    int64_t total = 60LL * (minutes + 60LL * hours);   /* the long constant widens the arithmetic */
    return total;
}
