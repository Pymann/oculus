#include <vector>

int total(const std::vector<int> &values)
{
    int sum = 0;
    for (std::vector<int>::const_iterator it = values.begin(); it != values.end(); ++it) {
        sum += *it;
    }
    return sum;
}
