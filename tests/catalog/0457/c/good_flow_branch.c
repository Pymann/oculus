#define _XOPEN_SOURCE 700
#include <stdlib.h>

static char branch_on_entry[] = "FEATURE=on";
static char branch_off_entry[] = "FEATURE=off";

int branch_set_feature(int enabled)
{
    char *chosen = (enabled != 0) ? branch_on_entry : branch_off_entry;
    return putenv(chosen);
}
