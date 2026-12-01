#include <stdint.h>

uint8_t fits(void)
{
    int32_t value = 200;
    return (uint8_t)value;
}

/* a value changed in a loop is not known: not reported */
uint8_t summed(int32_t count)
{
    int32_t total = 0;
    int32_t index;
    for (index = 0; index < count; ++index) {
        total += 300;
    }
    return (uint8_t)(total & 0xFF);
}
