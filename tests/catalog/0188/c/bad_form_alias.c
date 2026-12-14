#include <stdatomic.h>

typedef atomic_uint ticket_t;

unsigned int alias_ticket(void)
{
    ticket_t next;
    return atomic_load(&next);
}
