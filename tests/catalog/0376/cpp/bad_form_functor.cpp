#include <algorithm>
#include <vector>

struct CountingLess {
    int comparisons = 0;

    bool operator()(int left, int right)
    {
        ++comparisons;
        return left < right;
    }
};

void functor_sort(std::vector<int> &items)
{
    std::sort(items.begin(), items.end(), CountingLess());
}
