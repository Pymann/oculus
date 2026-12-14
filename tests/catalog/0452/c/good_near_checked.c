#include <time.h>

static int in_range(int value, int low, int high)
{
    return (value >= low) && (value <= high);
}

static const char *checked_text(const struct tm *moment)
{
    if (in_range(moment->tm_year, -1900, 8099) && in_range(moment->tm_mon, 0, 11) &&
        in_range(moment->tm_mday, 1, 31) && in_range(moment->tm_hour, 0, 23) &&
        in_range(moment->tm_min, 0, 59) && in_range(moment->tm_sec, 0, 60) &&
        in_range(moment->tm_wday, 0, 6)) {
        return asctime(moment);
    }
    return "invalid time";
}
