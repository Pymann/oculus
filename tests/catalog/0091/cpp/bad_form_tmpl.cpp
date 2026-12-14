#include <cstdint>

template <unsigned Bit>
std::uint32_t tmpl_flag()
{
    return std::uint32_t{1U} << Bit;
}

std::uint32_t tmpl_flags()
{
    return tmpl_flag<3U>() | tmpl_flag<32U>();
}
