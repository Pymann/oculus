#include <stdint.h>

struct record { uint8_t kind; uint32_t value; };

int same(const struct record *left, const struct record *right)
{
    return (left->kind == right->kind) && (left->value == right->value);
}
