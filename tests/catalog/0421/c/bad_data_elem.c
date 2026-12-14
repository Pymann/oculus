#include <stdlib.h>

void elem_weights(const char *const texts[], double weights[], int count)
{
    for (int index = 0; index < count; ++index) {
        weights[index] = atof(texts[index]);
    }
}
