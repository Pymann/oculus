#include <string>

char temp_first(int code)
{
    const char *text = std::to_string(code).c_str();
    return text[0];
}
