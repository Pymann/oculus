#define _POSIX_C_SOURCE 200809L
#include <time.h>

static const char *now_text(void)
{
    struct tm parts;
    const time_t now = time(NULL);
    if (localtime_r(&now, &parts) == NULL) {
        return "";
    }
    return asctime(&parts);
}
