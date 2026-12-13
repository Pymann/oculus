#include <cstddef>

std::size_t lambda_index()
{
    auto to_index = [](int position) { return static_cast<std::size_t>(position); };
    return to_index(-1);
}
