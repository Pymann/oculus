#include <stdlib.h>

struct alias_pair {
    int *data;
    int count;
};

int alias_consume(struct alias_pair *pair)
{
    const int count = pair->count;
    int *data = pair->data;
    int first = data[0];
    free(data);
    pair->data = NULL;
    return first + count;
}
