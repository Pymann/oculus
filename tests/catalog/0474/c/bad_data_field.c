#include <string.h>

struct part {
    char id[4];
    int count;
};

size_t field_id_length(void)
{
    const struct part item = { "A123", 1 };
    return strlen(item.id);
}
