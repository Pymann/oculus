#include <string>

char raii_first(int code)
{
    const std::string digits = std::to_string(code);
    const char *text = digits.c_str();   // the string lives until the end of the function
    return text[0];
}
