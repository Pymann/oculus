#include <stdint.h>

struct field_codec {
    uint32_t value;
    unsigned shift;
};

uint32_t field_encode(uint32_t value)
{
    struct field_codec codec;
    codec.value = value;
    codec.shift = 36U;
    return codec.value << codec.shift;
}
