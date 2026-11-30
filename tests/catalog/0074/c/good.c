#include <stdbool.h>

int score(bool passed)
{
    bool yes = (bool)1;
    return (passed && yes) ? 10 : 0;
}
