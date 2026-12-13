#include <stdlib.h>

void xfile_seed_from_clock(void);

int xfile_pick(int count)
{
    xfile_seed_from_clock();
    return rand() % count;
}
