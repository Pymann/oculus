#include <string.h>
#include <time.h>

void xfile_fill_date(struct tm *moment, int year)
{
    (void)memset(moment, 0, sizeof *moment);
    moment->tm_year = year - 1900;
    moment->tm_mday = 1;
}
