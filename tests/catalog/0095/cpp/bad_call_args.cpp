#include <utility>

std::pair<int, int> args_make(int position)
{
    return std::make_pair(++position, position);
}
