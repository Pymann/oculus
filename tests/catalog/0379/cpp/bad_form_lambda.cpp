#include <functional>
#include <string>
#include <utility>

std::function<std::size_t()> lambda_defer(std::string label, std::size_t &length)
{
    auto later = [kept = std::move(label)]() { return kept.size(); };
    length = label.size();
    return later;
}
