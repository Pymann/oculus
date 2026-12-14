#include <string>

const std::string &static_unit_name(const int &unit)
{
    static const std::string metric = "metric";
    static const std::string imperial = "imperial";
    return (unit == 0) ? metric : imperial;
}
