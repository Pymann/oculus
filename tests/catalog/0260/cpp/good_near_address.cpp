#include <cstdio>

int address_read(std::FILE *stream)
{
    int value = 0;
    if (std::fscanf(stream, "%d", &value) != 1) {
        return -1;
    }
    return value;
}
