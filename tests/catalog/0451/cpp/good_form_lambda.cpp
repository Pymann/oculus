#include <chrono>
#include <cstdint>
#include <random>

static int pick(int count)
{
    auto make_engine = []() {
        const auto ticks = std::chrono::system_clock::now().time_since_epoch().count();
        return std::mt19937_64(static_cast<std::uint64_t>(ticks));
    };
    auto engine = make_engine();
    std::uniform_int_distribution<int> range(0, count - 1);
    return range(engine);
}
