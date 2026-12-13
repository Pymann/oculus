#include <stdlib.h>
#include <string.h>

void loop_copy_all(char **targets, const char *const *names, int count)
{
    for (int index = 0; index < count; index++) {
        char *copy = malloc(strlen(names[index]));
        if (copy != NULL) {
            (void)strcpy(copy, names[index]);
        }
        targets[index] = copy;
    }
}
