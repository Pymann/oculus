#include <limits>

int next_identifier()
{
    int top = std::numeric_limits<int>::max();
    return top + 1;
}
