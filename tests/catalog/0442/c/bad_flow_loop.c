#include <stdlib.h>

int loop_rows(char **rows, size_t row_count, size_t columns, size_t cell)
{
    size_t index;
    for (index = 0U; index < row_count; ++index) {
        rows[index] = malloc(columns * cell);
        if (rows[index] == NULL) {
            return -1;
        }
    }
    return 0;
}
