#include <time.h>

static struct tm make_date(int year, int month, int day)
{
    struct tm moment = { 0 };
    moment.tm_year = year - 1900;
    moment.tm_mon = month - 1;
    moment.tm_mday = day;
    return moment;
}

const char *helper_date_text(int year, int month, int day)
{
    struct tm moment = make_date(year, month, day);
    return asctime(&moment);
}
