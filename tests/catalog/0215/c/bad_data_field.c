#include <errno.h>
#include <stdlib.h>

struct field_limits {
    unsigned long maximum;
    double scale;
};

void field_load(struct field_limits *limits, const char *maximum, const char *scale)
{
    errno = 0;
    limits->maximum = strtoul(maximum, NULL, 10);
    errno = 0;
    limits->scale = strtod(scale, NULL);
}
