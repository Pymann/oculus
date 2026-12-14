#include <algorithm>
#include <cstdio>
#include <vector>

bool io_all_positive(const std::vector<int> &items)
{
    return std::all_of(items.begin(), items.end(), [](int item) {
        std::printf("checking %d\n", item);
        return item > 0;
    });
}
