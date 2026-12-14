#include <vector>

int range_total(const std::vector<int> &values)
{
    int sum = 0;
    for (int value : values) {
        sum += value;
    }
    return sum;
}
