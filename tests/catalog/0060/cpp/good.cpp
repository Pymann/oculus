#include <string>
#include <vector>

std::size_t names_size(bool add)
{
    std::string name;            // class type: its constructor runs
    std::vector<int> values;
    int count{};                 // value-initialised
    if (add) {
        name = "x";
        values.push_back(1);
        ++count;
    }
    return name.size() + values.size() + static_cast<std::size_t>(count);
}
