#include <stdio.h>

#define STATE_FILE "state.dat"

void macro_save(void)
{
    FILE *input = fopen(STATE_FILE, "rb");
    FILE *output = fopen(STATE_FILE, "wb");
    if (input != NULL) {
        (void)fclose(input);
    }
    if (output != NULL) {
        (void)fclose(output);
    }
}
