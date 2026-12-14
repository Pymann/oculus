#include <stdlib.h>

char *local_page_grow(size_t size)
{
    const size_t page = 4096U;
    char *page_buffer = aligned_alloc(page, page);
    if (page_buffer == NULL) {
        return NULL;
    }
    page_buffer[0] = '\0';
    return realloc(page_buffer, size);
}
