#include <string.h>

static size_t frame_size(void)
{
    return 64U;
}

void helper_frame(void (*use)(unsigned char *))
{
    unsigned char frame[32];
    (void)memset(frame, 0, frame_size());
    use(frame);
}
