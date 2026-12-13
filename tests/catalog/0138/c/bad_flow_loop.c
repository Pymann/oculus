#include <string.h>

void loop_skip_blanks(char line[64])
{
    int rounds = 0;
    while ((line[0] == ' ') && (rounds < 63)) {
        (void)memcpy(line, line + 1, 63U);
        line[63] = '\0';
        rounds++;
    }
}
