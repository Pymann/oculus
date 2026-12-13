#include <stddef.h>

int branch_choose(int use_first)
{
    int first = 1;
    int second = 2;
    const int *chosen = NULL;
    if (use_first != 0) {
        chosen = &first;
    } else {
        chosen = &second;
    }
    return *chosen;
}
