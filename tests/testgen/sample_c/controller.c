/* Sample module for `oculus testgen`, stage 1 (see controller.h). */
#include "controller.h"

#include <string.h>

static unsigned ctl_ticks;

double ctl_lerp(double low, double high, double t)
{
    if (t <= 0.0) {
        return low;
    }
    if (t >= 1.0) {
        return high;
    }
    return low + (high - low) * t;
}

ctl_result ctl_step(ctl_config config, float error)
{
    ctl_result result;
    float value = config.kp * error;
    result.saturated = false;
    if (config.mode == MODE_OFF) {
        value = 0.0f;
    } else if (value > config.limit) {
        value = config.limit;
        result.saturated = true;
    } else if (value < -config.limit) {
        value = -config.limit;
        result.saturated = true;
    }
    result.output = value;
    return result;
}

int ctl_update(const ctl_config *config, float error, float *out)
{
    ctl_result step;
    if (config == NULL || out == NULL) {
        ctl_error_count++;
        return -1;
    }
    step = ctl_step(*config, error);
    *out = step.output;
    return step.saturated ? 1 : 0;
}

void ctl_reset(ctl_config *config)
{
    config->kp = 1.0f;
    config->limit = 100.0f;
    config->mode = MODE_OFF;
}

int ctl_parse_mode(const char *name, ctl_mode *mode)
{
    if (name == NULL) {
        return -1;
    }
    if (strcmp(name, "heat") == 0) {
        *mode = MODE_HEAT;
    } else if (strcmp(name, "cool") == 0) {
        *mode = MODE_COOL;
    } else if (name[0] == '\0' || strcmp(name, "off") == 0) {
        *mode = MODE_OFF;
    } else {
        return -2;
    }
    return 0;
}

int ctl_sample(ctl_filter filter, int raw)
{
    int value = filter(raw);
    if (value < 0) {
        return 0;
    }
    return value > 1000 ? 1000 : value;
}

unsigned ctl_tick(void)
{
    ctl_ticks++;
    return ctl_ticks;
}

int ctl_window_peak(const ctl_window *window)
{
    unsigned count = window->used < 4u ? window->used : 4u;
    int peak = 0;
    for (unsigned idx = 0; idx < count; idx++) {
        if (window->samples[idx] > peak) {
            peak = window->samples[idx];
        }
    }
    return peak;
}
