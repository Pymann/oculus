/* Sample module for `oculus testgen` (doc/testgen.md): range checks, a state
 * machine, a static helper, a call into the hardware layer and a buffer. */
#include "sensor.h"
#include "hal.h"

#define TEMP_MIN (-40)
#define TEMP_MAX 125

int clamp_temp(int raw)
{
    if (raw < TEMP_MIN) {
        return TEMP_MIN;
    }
    if (raw > TEMP_MAX) {
        return TEMP_MAX;
    }
    return raw;
}

static unsigned char scale_percent(unsigned int value, unsigned int full)
{
    if (full == 0u) {
        return 0u;
    }
    if (value >= full) {
        return 100u;
    }
    return (unsigned char)((value * 100u) / full);
}

sensor_state next_state(sensor_state state, int error)
{
    switch (state) {
    case SENSOR_IDLE:
        return (error != 0) ? SENSOR_FAULT : SENSOR_MEASURE;
    case SENSOR_MEASURE:
        return (error != 0) ? SENSOR_FAULT : SENSOR_IDLE;
    case SENSOR_FAULT:
        return (error != 0) ? SENSOR_FAULT : SENSOR_IDLE;
    default:
        return SENSOR_FAULT;
    }
}

int read_sensor(int channel)
{
    int raw;
    if ((channel < 0) || (channel > 3)) {
        return SENSOR_ERR;
    }
    raw = hal_read(channel);
    if (raw < 0) {
        hal_led(1);
        return SENSOR_ERR;
    }
    return clamp_temp(raw - 50);
}

unsigned char checksum(const unsigned char *buf, unsigned int len)
{
    unsigned char sum = 0u;
    unsigned int idx;
    if (buf == 0) {
        return 0u;
    }
    for (idx = 0u; idx < len; idx++) {
        sum = (unsigned char)(sum + buf[idx]);
    }
    return sum;
}

unsigned char sensor_level(unsigned short value)
{
    return scale_percent(value, 4095u);
}
