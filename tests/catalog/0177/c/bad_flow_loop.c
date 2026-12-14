#include <stdio.h>

void loop_records(FILE *stream, const int *values, int count)
{
    for (int i = 0; i < count; i++) {
        (void)fprintf(stream, "%d\n", values[i]);
        (void)fclose(stream);
    }
}
