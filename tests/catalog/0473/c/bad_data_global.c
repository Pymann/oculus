#include <string.h>

static char global_state[5];

const char *global_ready(void)
{
    (void)strcpy(global_state, "ready");
    return global_state;
}
