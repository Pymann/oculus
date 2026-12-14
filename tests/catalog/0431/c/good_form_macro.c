#include <stdio.h>

#define DEFAULT_LOG "application.log"

static FILE *open_default_log(void)
{
    return fopen(DEFAULT_LOG, "a");
}
