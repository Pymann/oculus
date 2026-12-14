#include <cstdlib>

template <typename T>
T parse_number(const char *text)
{
    return static_cast<T>(std::atoll(text));
}

short tmpl_parse(const char *text)
{
    return parse_number<short>(text);
}
