#include <string>

const std::string &branch_label(const std::string &name, const std::string &fallback)
{
    if (name.empty()) {
        return fallback;
    }
    return name;
}
