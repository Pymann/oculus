#include <cstdlib>

template <typename T>
T tmpl_parse()
{
    const char digits[2] = { '4', '2' };
    return static_cast<T>(std::atol(digits));
}

long tmpl_use()
{
    return tmpl_parse<long>();
}
