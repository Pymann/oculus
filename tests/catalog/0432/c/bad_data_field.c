#include <stdio.h>
#include <string.h>

struct field_entry {
    char text[64];
    int number;
};

int field_load(struct field_entry *entry, FILE *stream)
{
    if (fgets(entry->text, (int)sizeof entry->text, stream) == NULL) {
        return -1;
    }
    entry->text[strlen(entry->text) - 1U] = '\0';
    return 0;
}
