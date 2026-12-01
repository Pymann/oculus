#include <stddef.h>

int small(unsigned char code)
{
    return (code < 300) ? 1 : 0;
}

int negative(size_t length)
{
    if (length < 0u) {
        return 1;
    }
    return 0;
}

int scan(int value)
{
    if (value < 0) {
        return 0;
    } else {
        while (value < -3) {
        }
    }
    return 1;
}
