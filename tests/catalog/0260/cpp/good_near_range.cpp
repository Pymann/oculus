#include <vector>

int range_sum(const std::vector<int> &items)
{
    int sum = 0;
    for (int item : items) {
        sum += item;
    }
    return sum;
}
