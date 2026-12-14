#include <time.h>

static struct tm last_update;

void global_set_year(int year)
{
    last_update.tm_year = year - 1900;
    last_update.tm_mday = 1;
}

const char *global_last_update(void)
{
    return asctime(&last_update);
}
