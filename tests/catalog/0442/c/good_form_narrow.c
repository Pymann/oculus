#include <stdint.h>
#include <stdlib.h>

unsigned char *narrow_pixels(uint16_t width, uint16_t height)
{
    return malloc((size_t)width * height);
}
