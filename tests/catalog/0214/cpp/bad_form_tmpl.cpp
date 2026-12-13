#include <cerrno>
#include <cstdlib>

template <typename Number>
bool tmpl_convert(const char *text, Number &out)
{
    out = static_cast<Number>(std::strtoll(text, nullptr, 10));
    return errno != ERANGE;
}

bool tmpl_use(const char *text)
{
    int value = 0;
    return tmpl_convert(text, value);
}
