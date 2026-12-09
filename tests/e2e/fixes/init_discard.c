/* OC-0352 and OC-0126 fixes in C (tests/run_tests.sh), both opt-in. */
#include <stddef.h>
struct point { int x; int y; };
int next_value(void);
int sum(void)
{
    int count;
    unsigned int mask;
    double ratio;
    char letter;
    int *where;
    int table[4];
    struct point spot;
    next_value();
    count = 1; mask = 2U; ratio = 0.5; letter = 'a'; where = &count;
    table[0] = 3; spot.x = 4; spot.y = 5;
    return count + (int)mask + (int)ratio + letter + *where + table[0] + spot.x;
}
