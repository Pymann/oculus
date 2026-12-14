#include <stddef.h>
#include <string.h>

static const size_t global_record_size = 6000U;

int global_record(void)
{
    char record[global_record_size];
    (void)memset(record, 0, global_record_size);
    return record[0];
}
