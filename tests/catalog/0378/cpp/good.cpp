#include <string>
#include <utility>
#include <vector>

namespace example {

// A forwarding reference that is passed on goes through std::forward.
template <typename T>
void add(std::vector<std::string> &items, T &&item)
{
    items.emplace_back(std::forward<T>(item));
}

// A forwarding reference that is only read needs no std::forward.
template <typename T>
std::size_t size_of(T &&item)
{
    return item.size();   /* only read, not passed on */
}

// Generic lambdas forward with decltype of their parameter.
void use(std::vector<std::string> &items)
{
    add(items, std::string("x"));
    auto forwarder = [&items](auto &&value) { items.emplace_back(std::forward<decltype(value)>(value)); };
    forwarder("y");
    (void)size_of(items);
}

}  // namespace example
