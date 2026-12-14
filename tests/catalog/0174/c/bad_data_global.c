#include <stdio.h>

const char global_journal[] = "journal.txt";

void global_replay(void)
{
    FILE *input = fopen(global_journal, "r");
    FILE *output = fopen(global_journal, "a");
    if (output != NULL) {
        (void)fclose(output);
    }
    if (input != NULL) {
        (void)fclose(input);
    }
}
