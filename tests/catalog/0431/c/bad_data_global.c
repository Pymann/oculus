#include <stdio.h>

static const char modem_device[] = "/dev/ttyUSB0";

FILE *global_open_modem(void)
{
    return fopen(modem_device, "r+");
}
