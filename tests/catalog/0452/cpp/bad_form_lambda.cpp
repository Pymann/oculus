#include <ctime>

const char *lambda_text(int day)
{
    auto make = [day]() {
        std::tm moment{};
        moment.tm_year = 120;
        moment.tm_mday = day;
        return moment;
    };
    const std::tm moment = make();
    return std::asctime(&moment);
}
