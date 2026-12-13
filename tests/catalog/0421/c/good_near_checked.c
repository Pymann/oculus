#include <errno.h>
#include <limits.h>
#include <stdlib.h>

int checked_percent(const char *text, unsigned int *percent)
{
    char *end = NULL;
    errno = 0;
    const unsigned long value = strtoul(text, &end, 10);
    if ((errno != 0) || (end == text) || (*end != '\0') || (value > 100UL)) {
        return -1;
    }
    *percent = (unsigned int)value;
    return 0;
}
