#include <stdlib.h>
#include <time.h>

void xfile_seed_from_clock(void)
{
    srand((unsigned int)time(NULL));
}
