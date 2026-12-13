#include <stddef.h>
#include <stdlib.h>

/* the two tests disagree: the pointer is null where it is read */
int corr(int have)
{
    int stored = 5;
    const int *source = NULL;
    if (have != 0) {
        source = &stored;
    }
    if (have == 0) {
        return *source;
    }
    return 0;
}

/* the case that is taken when the pointer is null reads it */
int by_case(const int *ptr)
{
    int mode = 2;
    if (ptr == NULL) {
        mode = 1;
    }
    switch (mode) {
    case 1:
        return *ptr;
    default:
        return 0;
    }
}

/* the null arm of the conditional reaches the read */
int by_arm(const int *base, int use)
{
    const int *picked = use ? base : NULL;
    if (use == 0) {
        return *picked;
    }
    return 0;
}

/* the copy is read although only the original could have been tested */
int by_copy(void)
{
    int *made = malloc(sizeof *made);
    int *other = made;
    *other = 7;
    free(made);
    return 0;
}
