#include <time.h>

const char *param_text(const struct tm *moment)
{
    return asctime(moment);
}
