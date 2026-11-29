#include <algorithm>
#include <vector>

long count_large(std::vector<int> &items)
{
    int calls = 0;
    return std::count_if(items.begin(), items.end(),
                         [&calls](int item) { ++calls; return item > 10; });
}
