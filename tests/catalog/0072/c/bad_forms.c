#include <stdbool.h>
#include <stdint.h>

enum colour { RED, GREEN };
enum shape { ROUND, SQUARE };

void take(uint8_t value);

int16_t forms(int32_t number, bool done, enum colour shade, uint8_t *out)
{
    enum shape form = shade;
    uint8_t negative = -1;
    *out = number;
    take(number);
    (void)form;
    (void)negative;
    (void)done;
    return number;
}

int flag(int left, int right)
{
    return left < right;
}
