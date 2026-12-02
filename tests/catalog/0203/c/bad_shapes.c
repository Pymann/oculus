#include <string.h>

static char label[6];

void set_label(void)
{
    (void)strcpy(label, "status");
}

void clear(void)
{
    char buffer[8];
    (void)memset(buffer, 0, 16);
    (void)buffer;
}
