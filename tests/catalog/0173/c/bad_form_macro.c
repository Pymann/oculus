#include <stdlib.h>

#define RELEASE(pointer) free(pointer)

void macro_done(void)
{
    char scratch[64];
    scratch[0] = '\0';
    RELEASE(scratch);
}
