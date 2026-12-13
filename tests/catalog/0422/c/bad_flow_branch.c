#include <stddef.h>

int branch_pick(int use_local)
{
    int local = 3;
    int *chosen = NULL;
    if (use_local != 0) {
        chosen = &local;
    }
    return *chosen;
}
