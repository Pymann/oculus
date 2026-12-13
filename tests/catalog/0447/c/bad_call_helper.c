#include <stdlib.h>

struct helper_entry {
    int key;
    char *text;
};

static void destroy_entry(struct helper_entry *entry)
{
    free(entry->text);
    free(entry);
}

int helper_drop(struct helper_entry *entry)
{
    destroy_entry(entry);
    return entry->key;
}
