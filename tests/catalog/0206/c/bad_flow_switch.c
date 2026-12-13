#include <stdio.h>
#include <time.h>

void switch_stamp(time_t when, int zone)
{
    const struct tm *local = localtime(&when);
    if (local == NULL) {
        return;
    }
    switch (zone) {
    case 1: {
        const struct tm *utc = gmtime(&when);
        if (utc != NULL) {
            (void)printf("utc hour %d\n", utc->tm_hour);
        }
        break;
    }
    default:
        break;
    }
    (void)printf("local hour %d\n", local->tm_hour);
}
