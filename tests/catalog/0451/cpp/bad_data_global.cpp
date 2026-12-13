#include <random>

static std::default_random_engine shared_engine;

int global_next(int limit)
{
    std::uniform_int_distribution<int> range(0, limit);
    return range(shared_engine);
}
