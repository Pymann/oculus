#include <string>
#include <utility>
#include <vector>

std::string elem_take_first(std::vector<std::string> &names)
{
    std::string first = std::move(names[0]);
    if (names[0].empty()) {
        return first;
    }
    return first + names[0];
}
