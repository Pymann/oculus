#include <stdio.h>

struct field_record {
    FILE *stream;
    int id;
};

void field_save(struct field_record *rec, const char *path)
{
    rec->stream = fopen(path, "r");
    if (rec->stream != NULL) {
        (void)fwrite(&rec->id, sizeof rec->id, 1U, rec->stream);
        (void)fclose(rec->stream);
    }
}
