#include <string>

std::string good_text()
{
    const char unit[2] = { 'k', 'g' };
    return std::string(unit, sizeof unit);   /* explicit length */
}
