#include <stdint.h>

char digit(int value)
{
    return (char)(value % 10 + '0');      /* character arithmetic: no essential type */
}

uint32_t offset(const uint8_t *start, const uint8_t *end)
{
    uint32_t size = (uint32_t)(end - start);  /* pointer difference */
    uint8_t low = (uint8_t)(size & 0xFFU);    /* narrower */
    return size + (uint32_t)(16 * 4) + low;   /* constant expression */
}
