#include <stdio.h>

int loop_count_open(const char *const names[], int count)
{
    int opened = 0;
    for (int index = 0; index < count; ++index) {
        FILE *file = fopen(names[index], "r");
        if (file != NULL) {
            ++opened;
            (void)fclose(file);
        }
    }
    return opened;
}
