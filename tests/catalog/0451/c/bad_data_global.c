#include <stdlib.h>

static const unsigned int game_seed = 99U;

void global_start_game(void)
{
    srand(game_seed);
}

int global_draw_card(void)
{
    return rand() % 52;
}
