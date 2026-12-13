#include <stdlib.h>

struct alias_vector {
    double x;
    double y;
    double z;
};

struct alias_vector *alias_origin(void)
{
    void *raw = malloc(sizeof(double));
    struct alias_vector *origin = raw;
    if (origin != NULL) {
        origin->x = 0.0;
    }
    return origin;
}
