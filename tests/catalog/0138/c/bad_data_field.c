#include <string.h>

struct field_record {
    int id;
    char name[32];
};

void field_unquote(struct field_record *record)
{
    if (record->name[0] == '"') {
        (void)memcpy(record->name, &record->name[1], sizeof record->name - 1U);
    }
}
