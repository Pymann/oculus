#include <string.h>

#define DROP_FRONT(buffer, count) memcpy((buffer), (buffer) + (count), sizeof(buffer) - (count))

void macro_consume(void)
{
    char input[32] = "header:payload";
    (void)DROP_FRONT(input, 7U);
}
