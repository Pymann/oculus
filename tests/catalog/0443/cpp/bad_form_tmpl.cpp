#include <cstdint>

template <typename To, typename From>
To tmpl_convert(From value)
{
    return static_cast<To>(value);
}

std::int8_t tmpl_small()
{
    return tmpl_convert<std::int8_t>(200);
}
