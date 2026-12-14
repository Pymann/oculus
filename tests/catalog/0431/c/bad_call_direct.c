#include <fcntl.h>

int direct_open_serial(void)
{
    return open("/dev/ttyS0", O_RDWR | O_NOCTTY);
}
