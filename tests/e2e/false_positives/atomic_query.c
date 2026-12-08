/* OC-0098: an atomic load of an object that is not volatile only reads it;
 * a volatile read (line 12) and an atomic exchange (line 13) are reported. */
#include <stdint.h>
typedef struct { int32_t state; volatile int32_t flag; } device;
static int32_t device_state(const device *dev) { return __atomic_load_n(&dev->state, __ATOMIC_SEQ_CST); }
static int32_t device_flag(const device *dev) { return dev->flag; }
static int32_t device_take(device *dev) { return __atomic_exchange_n(&dev->state, 0, __ATOMIC_SEQ_CST); }

int poll_device(device *dev, int ready) {
    int count = 0;
    if (ready != 0 && device_state(dev) == 1) count++;
    if (ready != 0 && device_flag(dev) == 1) count++;
    if (ready != 0 && device_take(dev) == 1) count++;
    return count;
}
