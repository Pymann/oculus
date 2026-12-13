#include <ctime>
#include <string>

std::string local_text(const std::string &year)
{
    std::tm moment{};
    moment.tm_year = std::stoi(year) - 1900;
    moment.tm_mday = 1;
    return std::string(std::asctime(&moment));
}
