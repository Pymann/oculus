#include <stdio.h>
#include <string.h>

struct record {
    char text[64];
    size_t length;
};

void field_load(struct record *item, FILE *stream)
{
    if (fgets(item->text, (int)sizeof item->text, stream) == NULL) {
        item->length = strlen(item->text);
        return;
    }
    item->length = strlen(item->text);
}
