#include <random>

int local_roll()
{
    std::mt19937 engine;
    std::uniform_int_distribution<int> die(1, 6);
    return die(engine);
}
