#include <string.h>

void branch_move_front(char *buffer, size_t offset, size_t count)
{
    if (offset >= count) {
        (void)memcpy(buffer, buffer + offset, count);   /* ranges are disjoint */
    } else {
        (void)memmove(buffer, buffer + offset, count);
    }
}
