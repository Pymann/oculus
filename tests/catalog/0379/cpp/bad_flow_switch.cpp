#include <string>
#include <utility>
#include <vector>

std::size_t switch_route(std::vector<std::string> &fast, std::string message, int lane)
{
    std::size_t sent = 0;
    switch (lane) {
    case 0:
        fast.push_back(std::move(message));
        sent = 1;
        [[fallthrough]];
    case 1:
        sent += message.size();
        break;
    default:
        break;
    }
    return sent;
}
