#include <time.h>

const char *branch_shift(time_t stamp, int years)
{
    struct tm moment;
    const struct tm *local = localtime(&stamp);
    if (local == NULL) {
        return NULL;
    }
    moment = *local;
    if (years != 0) {
        moment.tm_year += years;
    }
    return asctime(&moment);
}
