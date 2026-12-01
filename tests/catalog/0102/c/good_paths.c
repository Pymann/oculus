#include <time.h>

#define LIMIT 10

/* the object changes between the two tests */
int changed(int value)
{
    if (value > 10) {
        value = 3;
        if (value > 5) {
            return 2;
        }
    }
    return 0;
}

/* the outer bound is a configuration macro */
int configured(int value)
{
    if (value > LIMIT) {
        if (value > 5) {
            return 2;
        }
    }
    return 0;
}

/* time_t may be signed or unsigned, depending on the platform */
int valid_time(time_t stamp)
{
    return (stamp >= 0) ? 1 : 0;
}

/* an unsigned value against -1 compares with its largest value */
int all_ones(unsigned int mask)
{
    return (mask == -1) ? 1 : 0;
}

int narrowed(int value)
{
    if (value > 10) {
        if (value > 15) {
            return 2;
        }
    }
    return 0;
}
