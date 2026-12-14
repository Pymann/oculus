#include <stdatomic.h>

int plain_read(void)
{
    _Atomic int flag;
    return flag + 1;
}
