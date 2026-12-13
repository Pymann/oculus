#include <string.h>

void branch_trim(char *text, int drop_first)
{
    const size_t length = strlen(text);
    if (drop_first && (length > 0U)) {
        (void)memcpy(text, text + 1, length);
    } else {
        text[length] = '\0';
    }
}
