#include <stdio.h>

const char *xfile_device_name(void);

FILE *xfile_open_device(void)
{
    return fopen(xfile_device_name(), "w");
}
