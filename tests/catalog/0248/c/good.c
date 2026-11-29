#include <stddef.h>
#include <stdint.h>

typedef float float32_t;

uint32_t checksum(const uint8_t *data, size_t length);
float32_t average(const int16_t *samples, size_t count);

int main(int argc, char **argv)
{
    (void)argv;
    return argc > 1;
}
