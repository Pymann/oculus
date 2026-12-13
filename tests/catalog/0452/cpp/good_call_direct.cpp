#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

static std::string year_text(int year)
{
    std::tm moment{};
    moment.tm_year = year - 1900;
    moment.tm_mday = 1;
    std::ostringstream out;
    out << std::put_time(&moment, "%Y-%m-%d");
    return out.str();
}
