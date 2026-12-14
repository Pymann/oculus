#include <time.h>

const char *elem_text(const struct tm *table, int index, int day)
{
    struct tm copy = table[index];
    copy.tm_mday = day;
    return asctime(&copy);
}
