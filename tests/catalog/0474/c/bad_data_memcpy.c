#include <string.h>

size_t memcpy_length(void)
{
    char word[4];
    (void)memcpy(word, "abcd", sizeof word);
    return strlen(word);
}
