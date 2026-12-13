#include <string.h>

void loop_rows(void (*use)(char (*)[8]))
{
    char rows[4][8];
    const char pattern[12] = "abcdefghijk";
    for (int row = 0; row < 4; row++) {
        (void)memcpy(rows[row], pattern, sizeof pattern);
    }
    use(rows);
}
