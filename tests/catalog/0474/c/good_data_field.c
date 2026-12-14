#include <string.h>

struct item_entry {
    char id[5];
    int count;
};

size_t field_length(void)
{
    const struct item_entry item = { "A123", 1 };
    return strlen(item.id);
}
