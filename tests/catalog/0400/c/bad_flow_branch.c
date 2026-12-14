#include <stddef.h>
#include <string.h>

size_t branch_copy(const char *text, int with_header)
{
    size_t length = 0U;
    if (with_header != 0) {
        length = 16U;
    }
    char scratch[length];
    (void)memset(scratch, 0, sizeof scratch);
    return sizeof scratch + strlen(text);
}
