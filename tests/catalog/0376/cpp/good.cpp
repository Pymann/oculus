#include <algorithm>
#include <vector>

long count_large(const std::vector<int> &items, int limit)
{
    return std::count_if(items.begin(), items.end(),
                         [limit](int item) { return item > limit; });
}

int total(const std::vector<int> &items)
{
    int sum = 0;
    std::for_each(items.begin(), items.end(), [&sum](int item) { sum += item; });
    return sum;
}
