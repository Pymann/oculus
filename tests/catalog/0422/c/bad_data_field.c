#include <stdlib.h>
#include <string.h>

struct field_entry {
    const char *key;
    const char *value;
};

size_t field_value_length(const char *key)
{
    struct field_entry entry;
    entry.key = key;
    entry.value = getenv(key);
    return strlen(entry.value);
}
