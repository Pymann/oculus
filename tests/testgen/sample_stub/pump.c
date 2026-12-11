#include "pump.h"

/* The mean of `count` (1 to 4) samples of `channel`, -1 for another count. */
int pump_average(int channel, int count)
{
    long long sum = 0;
    int idx;
    if (count < 1 || count > 4) {
        return -1;
    }
    for (idx = 0; idx < count; idx++) {
        sum += pump_read(channel);
    }
    return (int)(sum / count);
}

/* Reads `channel` until a value is not negative, at most three times: the
 * number of failed reads before, or -1 when all three failed.  Logs the result. */
int pump_prime(int channel)
{
    int tries;
    for (tries = 0; tries < 3; tries++) {
        int value = pump_read(channel);
        if (value >= 0) {
            pump_log(0, value * 0.5, "primed");
            return tries;
        }
    }
    pump_log(1, -1.0, 0);
    return -1;
}
