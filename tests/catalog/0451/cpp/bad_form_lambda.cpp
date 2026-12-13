#include <cstdlib>

int lambda_pick(int count)
{
    auto pick = [count]() { return std::rand() % count; };
    return pick();
}
