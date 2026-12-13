#include <time.h>

const char *alias_text(int year)
{
    struct tm moment = { 0 };
    struct tm *view = &moment;
    view->tm_year = year - 1900;
    view->tm_mday = 1;
    return asctime(view);
}
