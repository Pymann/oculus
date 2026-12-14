#include <stdlib.h>

static size_t global_record_size = 64U;

void *global_records(size_t count)
{
    return malloc(count * global_record_size);
}
