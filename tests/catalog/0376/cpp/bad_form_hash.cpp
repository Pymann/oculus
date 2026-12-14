#include <cstddef>
#include <functional>
#include <unordered_set>

static std::size_t hash_calls = 0;

struct TracingHash {
    std::size_t operator()(int value) const
    {
        ++hash_calls;
        return std::hash<int>()(value);
    }
};

std::size_t hash_unique(const int *items, int count)
{
    std::unordered_set<int, TracingHash> seen(items, items + count);
    return seen.size();
}
