#include <map>
#include <string>

int binding_total(const std::map<std::string, int> &table)
{
    int total = 0;
    for (const auto &[name, value] : table) {
        total += value;
    }
    return total;
}
