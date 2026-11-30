#include <stdbool.h>

typedef int BOOL;

static BOOL ready(void)
{
    return 1;
}

int step(const int *value)
{
    while (true) {
        if (ready()) {
            return *value;
        }
    }
}
