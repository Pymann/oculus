#include <stdint.h>
#include <string.h>

void fill(uint32_t *target, const uint32_t *source, size_t count)
{
    (void)memcpy(target, source, count * sizeof *source);
}
