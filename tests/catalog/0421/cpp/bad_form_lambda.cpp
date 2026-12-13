#include <cstdlib>
#include <string>
#include <vector>

std::vector<double> lambda_values(const std::vector<std::string> &texts)
{
    std::vector<double> values;
    auto convert = [](const std::string &text) { return std::atof(text.c_str()); };
    for (const std::string &text : texts) {
        values.push_back(convert(text));
    }
    return values;
}
