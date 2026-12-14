#include <stdlib.h>

int switch_finish(int *values, int mode)
{
    switch (mode) {
    case 0:
        free(values);
        break;
    case 1:
        values[0] = 0;
        free(values);
        break;
    default:
        free(values);
        break;
    }
    return values[0];
}
