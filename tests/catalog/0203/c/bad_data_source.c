#include <string.h>

/* reads 16 bytes from a 4-byte source */
void source_copy(char target[16])
{
    const char code[4] = "abc";
    (void)memcpy(target, code, 16U);
}
