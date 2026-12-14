#include <stdlib.h>

unsigned int xfile_default_seed(void);

int xfile_value(void)
{
    srand(xfile_default_seed());
    return rand();
}
