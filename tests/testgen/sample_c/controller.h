/* Sample module for `oculus testgen` (doc/testgen.md), stage 1: floating point,
 * strings, structs by value and by pointer, out parameters, global variables,
 * a function pointer and a struct return. */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <stdbool.h>

typedef enum { MODE_OFF, MODE_HEAT, MODE_COOL } ctl_mode;

typedef struct {
    float kp;
    float limit;
    ctl_mode mode;
} ctl_config;

typedef struct {
    float output;
    bool saturated;
} ctl_result;

typedef int (*ctl_filter)(int raw);

typedef struct {
    short samples[4];
    unsigned char used;
} ctl_window;

extern int ctl_error_count;   /* defined in another unit */

double ctl_lerp(double low, double high, double t);
ctl_result ctl_step(ctl_config config, float error);
int ctl_update(const ctl_config *config, float error, float *out);
void ctl_reset(ctl_config *config);
int ctl_parse_mode(const char *name, ctl_mode *mode);
int ctl_sample(ctl_filter filter, int raw);
unsigned ctl_tick(void);
int ctl_window_peak(const ctl_window *window);

#endif
