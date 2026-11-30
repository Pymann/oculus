#include <stdbool.h>
#include <stdint.h>

enum colour { RED, GREEN };

uint8_t forms(uint8_t low, uint8_t high, bool done, enum colour shade)
{
    uint8_t mask = ~low;                  /* ~ keeps the unsigned type */
    uint8_t pick = done ? low : high;     /* both branches uint8_t */
    enum colour same = shade;
    enum colour first = RED;
    bool both = done && (low < high);
    char letter = 'a';
    uint32_t count = 0;
    uint8_t bit = done ? 1U : 0U;         /* each constant fits */
    (void)bit;
    (void)same;
    (void)first;
    (void)both;
    (void)letter;
    (void)count;
    return (uint8_t)(mask & pick);
}
