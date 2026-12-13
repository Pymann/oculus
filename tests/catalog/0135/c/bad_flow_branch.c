#include <stddef.h>

int branch_select(int use_default, const int **chosen)
{
    int fallback = 42;
    if (use_default) {
        *chosen = &fallback;
    } else {
        *chosen = NULL;
    }
    return use_default;
}
