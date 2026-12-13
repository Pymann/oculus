#include <errno.h>
#include <stdlib.h>

/* one reset for two conversions: the second call may see the first one's ERANGE */
int line_range(const char *low_text, const char *high_text, long *low, long *high)
{
    errno = 0;
    *low = strtol(low_text, NULL, 10);
    *high = strtol(high_text, NULL, 10);
    return errno == 0;
}
