#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void branch_greet(const char *name)
{
    char *label;
    if (name != NULL) {
        label = malloc(strlen(name) + 1U);
        if (label == NULL) {
            return;
        }
        (void)strcpy(label, name);
    } else {
        label = "guest";
    }
    (void)puts(label);
    free(label);
}
