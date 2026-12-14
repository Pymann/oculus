#include <string.h>

int loop_keyword(const char *token)
{
    static const char *const words[3] = { "if", "else", "while" };
    for (int index = 0; index < 3; index++) {
        if (memcmp(token, words[index], strlen(words[index]) + 1U) == 0) {
            return index;
        }
    }
    return -1;
}
