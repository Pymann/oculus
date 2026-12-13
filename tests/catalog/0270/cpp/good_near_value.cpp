#include <string>

std::string value_label(const std::string &name, const std::string &fallback)
{
    if (name.empty()) {
        return fallback;
    }
    return name;
}
