#include <stdatomic.h>

static atomic_int request_count;

void count_request(void)
{
    atomic_fetch_add(&request_count, 1);
}
