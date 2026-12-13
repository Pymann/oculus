#include <time.h>

static const char *utc_text(time_t stamp)
{
    const struct tm *moment = gmtime(&stamp);
    return (moment != NULL) ? asctime(moment) : "";
}
