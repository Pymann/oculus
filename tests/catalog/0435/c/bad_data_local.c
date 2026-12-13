#include <stdio.h>

int local_sync(const char *first_name, const char *second_name)
{
    fpos_t position;
    int result = -1;
    FILE *first = fopen(first_name, "r");
    FILE *second = fopen(second_name, "r");
    if ((first != NULL) && (second != NULL) && (fgetpos(first, &position) == 0)) {
        result = fsetpos(second, &position);
    }
    if (first != NULL) {
        (void)fclose(first);
    }
    if (second != NULL) {
        (void)fclose(second);
    }
    return result;
}
