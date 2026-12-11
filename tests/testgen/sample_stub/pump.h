/* Sample module for `oculus testgen` (doc/testgen.md section 5.1): the stubs
 * record their arguments per call, and a `sequence` axis gives a stub a return
 * value per call. */
#ifndef PUMP_H
#define PUMP_H

int pump_read(int channel);                            /* defined elsewhere: a stub */
void pump_log(int code, double level, const char *text); /* a stub */

int pump_average(int channel, int count);
int pump_prime(int channel);

#endif
