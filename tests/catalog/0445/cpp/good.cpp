#include <vector>

int vector_mean(const std::vector<int> &values)
{
    if (values.empty()) {
        return 0;
    }
    int sum = 0;
    for (int value : values) {
        sum += value;
    }
    return sum / static_cast<int>(values.size());
}
