#include <stdio.h>
#include <time.h>

const char *early_parse(const char *text)
{
    struct tm moment = { 0 };
    if (sscanf(text, "%d %d", &moment.tm_year, &moment.tm_mday) != 2) {
        return NULL;
    }
    if ((moment.tm_year < 0) || (moment.tm_year > 8099)) {
        return NULL;
    }
    return asctime(&moment);
}
