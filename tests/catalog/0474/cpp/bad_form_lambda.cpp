#include <cstring>
#include <string>

std::string lambda_text()
{
    char unit[2];
    unit[0] = 'k';
    unit[1] = 'g';
    auto as_string = [&unit]() { return std::string(unit, std::strlen(unit)); };
    return as_string();
}
