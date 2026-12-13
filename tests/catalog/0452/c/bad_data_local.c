#include <stdio.h>
#include <time.h>

const char *local_parse(const char *text)
{
    struct tm moment = { 0 };
    if (sscanf(text, "%d-%d-%d", &moment.tm_year, &moment.tm_mon, &moment.tm_mday) != 3) {
        return NULL;
    }
    moment.tm_year -= 1900;
    moment.tm_mon -= 1;
    return asctime(&moment);
}
