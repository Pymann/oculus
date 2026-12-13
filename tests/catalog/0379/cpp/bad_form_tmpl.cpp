#include <utility>
#include <vector>

template <typename Container>
std::size_t tmpl_append(std::vector<Container> &target, Container item)
{
    target.push_back(std::move(item));
    return item.size();
}

std::size_t tmpl_use(std::vector<std::vector<int>> &target)
{
    return tmpl_append(target, std::vector<int>(3, 1));
}
