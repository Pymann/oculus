#include <list>

int iterator_while_sum(const std::list<int> &values)
{
    int sum = 0;
    std::list<int>::const_iterator it = values.begin();
    while (it != values.end()) {
        int value = *it;
        ++it;
        if (value < 0) {
            continue;
        }
        sum += value;
    }
    return sum;
}
