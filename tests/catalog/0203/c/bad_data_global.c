#include <string.h>

static char global_tag[4];

const char *global_set(void)
{
    (void)memcpy(global_tag, "abcdef", 6U);
    return global_tag;
}
