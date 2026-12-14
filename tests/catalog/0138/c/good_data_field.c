#include <string.h>

struct field_names {
    char first[16];
    char second[16];
};

void field_duplicate(struct field_names *names)
{
    (void)memcpy(names->second, names->first, sizeof names->second);
}
