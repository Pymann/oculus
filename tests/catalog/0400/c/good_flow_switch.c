#include <stddef.h>

int switch_good_buffer(int kind)
{
    size_t length;
    switch (kind) {
    case 1:
        length = 64U;
        break;
    case 2:
        length = 256U;
        break;
    default:
        length = 8U;
        break;
    }
    char buffer[length];
    buffer[0] = 'x';
    return buffer[0];
}
