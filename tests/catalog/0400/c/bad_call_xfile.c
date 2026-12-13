#include <stddef.h>

size_t xfile_record_count(void);

int xfile_records(void)
{
    long records[xfile_record_count()];
    records[0] = 1L;
    return (int)records[0];
}
