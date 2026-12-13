#include <algorithm>
#include <vector>

bool local_any_square_large(const std::vector<int> &items)
{
    return std::any_of(items.begin(), items.end(), [](int item) {
        int square = item;
        square *= item;
        return square > 1000;
    });
}
