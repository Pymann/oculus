#include <memory>
#include <string>
#include <utility>
#include <vector>

std::size_t store(std::vector<std::string> &items, std::string name, bool keep)
{
    std::size_t size = name.size();
    if (keep) {
        items.push_back(std::move(name));
    } else {
        name.clear();
    }
    name = "next";   /* assigned again: fine */
    return size + name.size();
}

bool hand_over(std::unique_ptr<int> &target, std::unique_ptr<int> source)
{
    target = std::move(source);
    return source == nullptr;
}
