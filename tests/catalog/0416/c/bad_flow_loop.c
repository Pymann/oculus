#include <stdio.h>

struct loop_sample {
    unsigned char channel;
    int value;
};

void loop_dump(FILE *file, const int *values, int count)
{
    int index;
    for (index = 0; index < count; ++index) {
        struct loop_sample sample;
        sample.channel = (unsigned char)(index & 0xff);
        sample.value = values[index];
        (void)fwrite(&sample, sizeof sample, 1, file);
    }
}
