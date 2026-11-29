#include <string>
#include <utility>
#include <vector>

std::size_t store(std::vector<std::string> &items, std::string name)
{
    items.push_back(std::move(name));
    return name.size();
}
