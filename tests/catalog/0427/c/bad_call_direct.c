#include <string.h>

struct direct_table {
    int entries[8];
};

static const struct direct_table direct_empty = {{0}};

void direct_fill(void)
{
    (void)memset((void *)&direct_empty, 0xFF, sizeof direct_empty);
}
