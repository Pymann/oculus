#include <time.h>

void xfile_fill_date(struct tm *moment, int year);

const char *xfile_date_text(int year)
{
    struct tm moment;
    xfile_fill_date(&moment, year);
    return asctime(&moment);
}
