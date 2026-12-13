#include <cstdint>

bool alias_is_nan(const float *sample)
{
    const std::uint32_t *bits = reinterpret_cast<const std::uint32_t *>(sample);
    return (*bits & 0x7FFFFFFFU) > 0x7F800000U;
}
