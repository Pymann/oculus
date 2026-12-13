#include <string.h>

static int strtok_count_fields(void)
{
    char line[] = "alpha,beta,gamma";
    int fields = 0;
    for (char *token = strtok(line, ","); token != NULL; token = strtok(NULL, ",")) {
        fields++;
    }
    return fields;
}
