#include <string.h>

void elem_row(void (*use)(char (*)[8]))
{
    char rows[4][8];
    (void)memset(rows, 0, sizeof rows);   /* the whole array */
    (void)memset(rows[1], '-', sizeof rows[1]);
    use(rows);
}
