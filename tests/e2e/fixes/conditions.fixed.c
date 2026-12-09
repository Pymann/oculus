/* OC-0103 fixes in C (tests/run_tests.sh): NULL for pointers when it is defined. */
#include <stddef.h>
int pick(const int *ptr, unsigned int mask, char letter)
{
    int out = 0;
    if (ptr != NULL) { out = 1; }
    if ((mask & 2U) == 0U) { out = 2; }
    while (letter != '\0') { letter = 0; }
    return out;
}
