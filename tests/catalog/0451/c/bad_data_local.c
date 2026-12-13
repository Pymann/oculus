#include <stdlib.h>

void local_shuffle(int *items, int count)
{
    const unsigned int seed = 7U;
    int index;
    srand(seed);
    for (index = count - 1; index > 0; --index) {
        const int other = rand() % (index + 1);
        const int saved = items[index];
        items[index] = items[other];
        items[other] = saved;
    }
}
