/* Hardware access of the sample sensor module.  Not defined in the module: the
 * test harness replaces it with a stub. */
#ifndef HAL_H
#define HAL_H

int hal_read(int channel);
void hal_led(int on);

#endif
