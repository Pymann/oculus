#include <time.h>

static size_t date_text(char *buffer, size_t size, int year, int day)
{
    struct tm moment = { 0 };
    moment.tm_year = year - 1900;
    moment.tm_mday = day;
    if (size == 0U) {
        return 0U;
    }
    return strftime(buffer, size, "%a %b %d %H:%M:%S %Y", &moment);
}
