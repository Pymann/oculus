#include <time.h>

struct event {
    struct tm when;
    int priority;
};

const char *field_event_time(const struct event *item)
{
    return asctime(&item->when);
}
