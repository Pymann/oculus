#include <cstdint>

union FloatWord {
    float number;
    std::uint32_t word;
};

bool union_is_negative(float value)
{
    FloatWord view;
    view.number = value;
    return (view.word >> 31) != 0U;
}
