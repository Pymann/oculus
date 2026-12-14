#include <stdlib.h>

struct field_frame {
    size_t size;
    unsigned char *pixels;
};

int field_resize(struct field_frame *frame, size_t size)
{
    unsigned char *pixels;
    frame->pixels = aligned_alloc(64U, 1024U);
    if (frame->pixels == NULL) {
        return -1;
    }
    pixels = realloc(frame->pixels, size);
    if (pixels == NULL) {
        return -1;
    }
    frame->pixels = pixels;
    frame->size = size;
    return 0;
}
