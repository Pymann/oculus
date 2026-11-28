#include <stdio.h>

static FILE *open_config(void)
{
    return fopen("settings.json", "r");
}
