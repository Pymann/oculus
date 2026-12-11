/* Sample module for `oculus testgen` (doc/testgen.md). */
#ifndef SENSOR_H
#define SENSOR_H

#define SENSOR_ERR (-1000)

typedef enum { SENSOR_IDLE, SENSOR_MEASURE, SENSOR_FAULT } sensor_state;

int clamp_temp(int raw);
sensor_state next_state(sensor_state state, int error);
int read_sensor(int channel);
unsigned char checksum(const unsigned char *buf, unsigned int len);
unsigned char sensor_level(unsigned short value);

#endif
