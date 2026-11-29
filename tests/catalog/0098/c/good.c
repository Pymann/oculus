#include <string.h>

int consume(int *budget);

int ready(int enabled, int *budget, const char *name)
{
    int consumed = consume(budget);
    return enabled && consumed && (strlen(name) > 0U);
}
