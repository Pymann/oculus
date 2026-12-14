#include <string>
#include <utility>
#include <vector>

void loop_refill(std::vector<std::string> &slots, int count)
{
    std::string text;
    for (int index = 0; index < count; index++) {
        text = std::to_string(index);
        slots.push_back(std::move(text));
    }
}
