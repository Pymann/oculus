#include <cstdint>

union Slot {
    float real;
    std::uint32_t whole;
};

float union_same_member(float value)
{
    Slot slot;
    slot.real = value;
    return slot.real * 2.0F;
}
