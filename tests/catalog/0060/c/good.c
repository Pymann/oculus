#include <string.h>

void load(int *target);

int pick(int flag)
{
    int value;
    int loaded;
    char name[8];
    if (flag > 0) {
        value = 1;
    } else {
        value = 0;
    }
    load(&loaded);
    memset(name, 0, sizeof name);
    return value + loaded + name[0];
}
