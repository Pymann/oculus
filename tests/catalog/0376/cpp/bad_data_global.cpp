#include <algorithm>
#include <vector>

int global_last_seen = 0;

bool global_has_large(const std::vector<int> &items)
{
    return std::find_if(items.begin(), items.end(), [](int item) {
               global_last_seen = item;
               return item > 100;
           }) != items.end();
}
