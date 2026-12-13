#include <string>
#include <utility>
#include <vector>

void loop_fill(std::vector<std::string> &slots, int count)
{
    std::string text = "empty";
    for (int index = 0; index < count; index++) {
        slots.push_back(std::move(text));
    }
}
