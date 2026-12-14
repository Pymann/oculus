#include <stdlib.h>

struct field_image {
    size_t width;
    size_t height;
};

unsigned char *field_pixels(const struct field_image *image)
{
    return malloc(image->width * image->height);
}
