#include <stdio.h>
#include <stdlib.h>

void loop_rounds(int rounds)
{
    int round;
    for (round = 0; round < rounds; ++round) {
        srand((unsigned int)round + 1U);
        (void)printf("round %d: %d\n", round, rand() % 10);
    }
}
