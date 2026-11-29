#include <stdbool.h>

int first_negative(const int *items, int count)
{
    bool found = false;
    int index;
    for (index = 0; (index < count) && !found; index++) {
        if (items[index] < 0) {
            found = true;
        }
    }
    return found ? index - 1 : -1;
}
