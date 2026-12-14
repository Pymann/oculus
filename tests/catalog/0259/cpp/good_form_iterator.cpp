#include <list>

int iterator_for_sum(const std::list<int> &values)
{
    int sum = 0;
    for (std::list<int>::const_iterator it = values.begin(); it != values.end(); ++it) {
        if (*it < 0) {
            continue;
        }
        sum += *it;
    }
    return sum;
}
