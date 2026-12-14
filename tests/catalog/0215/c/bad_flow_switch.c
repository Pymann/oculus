#include <errno.h>
#include <stdlib.h>

double switch_number(char unit, const char *text)
{
    double value = 0.0;
    errno = 0;
    switch (unit) {
    case 'k':
        value = 1000.0 * strtod(text, NULL);
        if (errno == ERANGE) {
            return 0.0;
        }
        break;
    case 'm':
        value = 0.001 * strtod(text, NULL);
        break;
    default:
        break;
    }
    return value;
}
