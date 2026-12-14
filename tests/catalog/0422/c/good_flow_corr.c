#include <stddef.h>

int corr_read(int have)
{
    int stored = 5;
    const int *source = NULL;
    if (have != 0) {
        source = &stored;
    }
    if (have != 0) {
        return *source;
    }
    return 0;
}
