#include <string.h>

void param_reset(int (*values)[4])
{
    (void)memset(*values, 0, 5U * sizeof(int));
}
