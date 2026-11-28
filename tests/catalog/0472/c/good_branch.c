#include <string.h>

static void label(char *buffer, int has_buffer)
{
    const char *text = "none";
    if (has_buffer) {
        (void)memcpy(buffer, text, 5U);   /* writes to the buffer, not to the literal */
    }
}
