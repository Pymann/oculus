#include <stdio.h>
#include <string.h>

long loop_total_size(FILE *list)
{
    char line[256];
    long total = 0;
    while (fgets(line, sizeof line, list) != NULL) {
        FILE *item;
        line[strcspn(line, "\n")] = '\0';
        item = fopen(line, "rb");
        if (item == NULL) {
            continue;
        }
        if (fseek(item, 0L, SEEK_END) == 0) {
            total += ftell(item);
        }
        (void)fclose(item);
    }
    return total;
}
