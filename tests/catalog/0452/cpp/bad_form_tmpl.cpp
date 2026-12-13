#include <ctime>

template <typename Number>
const char *year_text(Number year)
{
    std::tm moment{};
    moment.tm_year = static_cast<int>(year) - 1900;
    moment.tm_mday = 1;
    return std::asctime(&moment);
}

const char *tmpl_text(long year)
{
    return year_text(year);
}
