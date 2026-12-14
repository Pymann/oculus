#include <cerrno>
#include <cstdlib>

template <typename Number>
Number tmpl_convert(const char *text)
{
    errno = 0;
    return static_cast<Number>(std::strtoll(text, nullptr, 10));
}

short tmpl_use(const char *text)
{
    return tmpl_convert<short>(text);
}
