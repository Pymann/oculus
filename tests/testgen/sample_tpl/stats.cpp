#include "stats.hpp"

namespace stats {

int bounded_sum(int left, int right)
{
    Accumulator<int> acc(0);
    acc.add(bound(left, -100, 100));
    acc.add(bound(right, -100, 100));
    return acc.total();
}

int sum(const std::vector<int> &items)
{
    long long total = 0;
    for (int item : items) {
        total += item;
    }
    if (total > 1000000) {
        return 1000000;
    }
    return static_cast<int>(total);
}

void drop_negative(std::vector<int> &items)
{
    std::vector<int> kept;
    for (int item : items) {
        if (item >= 0) {
            kept.push_back(item);
        }
    }
    items = kept;
}

std::size_t word_count(const std::string &text)
{
    std::size_t words = 0;
    bool inside = false;
    for (char ch : text) {
        if (ch == ' ') {
            inside = false;
        } else if (!inside) {
            inside = true;
            words++;
        }
    }
    return words;
}

std::string label(const std::string &unit)
{
    if (unit == "V") {
        return "volt";
    }
    if (unit == "A") {
        return "ampere";
    }
    return "unknown";
}

void trim_right(std::string &text)
{
    while (!text.empty() && text.back() == ' ') {
        text.pop_back();
    }
}

} // namespace stats
