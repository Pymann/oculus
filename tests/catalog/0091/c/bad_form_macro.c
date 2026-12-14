#include <stdint.h>

#define REG_WIDTH 32U

uint32_t macro_overflow_flag(uint32_t reg)
{
    return reg & ((uint32_t)1U << REG_WIDTH);
}
