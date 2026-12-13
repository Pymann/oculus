#include <stdio.h>

long loop_total_size(const char *const names[], int count)
{
    long total = 0;
    for (int index = 0; index < count; ++index) {
        FILE *file = fopen(names[index], "rb");
        while (fgetc(file) != EOF) {
            ++total;
        }
        (void)fclose(file);
    }
    return total;
}
